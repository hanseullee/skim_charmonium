"""run_skim.py 가 쓰는 도구: 명령 실행, 동시 실행, paths.conf 읽기, 표 찍기.

스킴 계산은 여기에 없다 (macros/ 의 매크로가 한다). 명령을 화면에 "[cmd] ..." 로 그대로 찍고 실행하는 일만 한다.
그 줄을 복사하면 매크로 하나만 손으로 돌릴 수 있다.  jpsi_final/0_config/runtools.py 와 같은 꼴이다.
"""
import ast
import concurrent.futures
import datetime
import glob
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys
import threading
import time
import unicodedata

HOME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))     # skimed_final
_T0 = time.time()
_ROOT_ON = None
DRY = False          # True 이면 명령을 찍기만 한다 (실행 파일의 DRY_RUN 또는 --dry-run)
ROOT_SETUP = ""      # paths.conf 의 ROOT_SETUP (비어 있으면 config/root_env.sh 가 찾는다)


# ---------------------------------------------------------------- 화면 출력
def say(text):
    """시각과 지난 시간을 붙여 한 줄 찍는다."""
    now = datetime.datetime.now().strftime("%H:%M:%S")
    print(f"[{now} +{int((time.time() - _T0) / 60)} min] {text}", flush=True)


def section(title):
    print(f"\n================ {title} ================", flush=True)


def show(label, path, must_exist=False):
    """읽는 파일·쓰는 폴더를 찍는다. must_exist 인데 없으면 멈춘다."""
    missing = must_exist and not os.path.exists(path)
    print(f"  {label}{' ' * max(1, 22 - width(label))} {path}{'   (없음)' if missing else ''}", flush=True)
    if missing and not DRY:
        sys.exit(f"[멈춤] 입력이 없다: {path}")


def stop(text):
    sys.exit(f"[멈춤] {text}")


def width(text):
    """화면에서 차지하는 칸 수 (한글은 2 칸)."""
    return sum(2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1 for ch in str(text))


def table(header, rows, right=()):
    """표를 글로 만든다. right = 오른쪽으로 붙일 열 번호."""
    rows = [[str(c) for c in row] for row in rows]
    cols = len(header)
    sizes = [max(width(header[i]), *(width(r[i]) for r in rows)) if rows else width(header[i]) for i in range(cols)]

    def line(cells):
        out = []
        for i, cell in enumerate(cells):
            pad = " " * (sizes[i] - width(cell))
            out.append(pad + cell if i in right else cell + pad)
        return "  | " + " | ".join(out) + " |"

    rule = "  |-" + "-|-".join("-" * s for s in sizes) + "-|"
    return "\n".join([line(header), rule] + [line(r) for r in rows])


# ---------------------------------------------------------------- 명령줄에서 맨 위 변수 바꾸기
def cli_overrides(variables, argv=None):
    """python3 run_skim.py 이름=값 ... 으로 실행 파일 맨 위의 변수를 바꾼다. --dry-run 은 DRY_RUN=True.
    조건 묶음 (dict) 의 한 칸은 "묶음.칸=값" (예 RUN3_PB.MASS_DATA=[2.6,3.5]).
    "칸=값" 만 적으면 그 칸이 있는 모든 묶음에 넣는다 (예 SIGN=ALL)."""
    global DRY
    for arg in (sys.argv[1:] if argv is None else argv):
        if arg in ("--dry-run", "-n"):
            variables["DRY_RUN"] = True
            continue
        if "=" not in arg:
            stop(f"모르는 인자: {arg}   (쓰는 법: 이름=값, 예 OUT_NAME=test1 SAMPLES=Run3_PbPb2023_Data)")
        name, value = arg.split("=", 1)
        try:
            value = ast.literal_eval(value)
        except (ValueError, SyntaxError):
            pass
        if "." in name:
            block, key = name.split(".", 1)
            if not isinstance(variables.get(block), dict) or key not in variables[block]:
                stop(f"이 실행 파일에 없는 조건: {name}")
            variables[block][key] = value
        elif name in variables:
            variables[name] = value
        else:
            blocks = [k for k, v in variables.items() if k.isupper() and isinstance(v, dict) and name in v]
            if not blocks:
                stop(f"이 실행 파일에 없는 변수: {name}")
            for block in blocks:
                variables[block][name] = value
            print(f"[알림] {name} = {value!r} 를 조건 묶음 {', '.join(blocks)} 에 넣었다", flush=True)
    DRY = bool(variables.get("DRY_RUN", False))


# ---------------------------------------------------------------- paths.conf
def load_paths(path):
    """paths.conf 를 읽는다. 돌려주는 값 = {이름: [경로, ...]} (적힌 순서 그대로, $이름 은 바꾼 뒤)."""
    values = {}
    if not os.path.exists(path):
        stop(f"입력 목록이 없다: {path}")
    for number, raw in enumerate(open(path), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        match = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*(\+?=)\s*(.*)$", line)
        if not match:
            stop(f"{path} 의 {number} 번째 줄을 읽을 수 없다 ('이름 = 경로' 꼴이어야 한다): {raw.strip()}")
        name, op, value = match.group(1), match.group(2), match.group(3).strip()
        value = re.sub(r"\$\{?([A-Za-z_][A-Za-z0-9_]*)\}?",
                       lambda m: values[m.group(1)][0] if values.get(m.group(1)) else stop(f"{path} {number} 번째 줄: ${m.group(1)} 이 앞에 없다"),
                       value)
        if op == "=":
            values[name] = [value] if value else []
        else:
            values.setdefault(name, [])
            if value:
                values[name].append(value)
    return values


def natural_key(text):
    """파일 이름 속 숫자를 수로 비교한다 (…Prime2 가 …Prime10 앞)."""
    return [int(part) if part.isdigit() else part for part in re.split(r"(\d+)", text)]


def expand(patterns):
    """glob 를 풀어 파일 목록으로. 패턴마다 자연 순서로 정렬하고, 적힌 순서를 지킨다."""
    files = []
    for pattern in patterns:
        found = sorted(glob.glob(pattern), key=natural_key)
        files.extend(found if found else [])
    return files


def absolute(path):
    """skimed_final 기준 상대 경로를 절대 경로로 (실행 파일을 어디서 돌려도 같은 곳)."""
    return path if os.path.isabs(path) else os.path.join(HOME, path)


# ---------------------------------------------------------------- ROOT
def root_on():
    """ROOT 를 켜는 bash 명령. 이미 켜져 있으면 (6.30 이상) 빈 문자열: 켜져 있는 것을 그대로 쓴다.
    켜져 있지 않으면 config/root_env.sh 가 찾는다 (6.34 먼저). SKIM_CONDA_ENV, SKIM_ROOT_VERSION 을 정했으면 그것을 따른다."""
    global _ROOT_ON
    if _ROOT_ON is None:
        if ROOT_SETUP.strip():
            _ROOT_ON = ROOT_SETUP.strip()
            return _ROOT_ON
        version = ""
        if shutil.which("root-config") and shutil.which("root"):
            version = subprocess.run(["root-config", "--version"], capture_output=True, text=True).stdout.strip()
        number = re.match(r"(\d+)\.(\d+)", version)
        usable = bool(number) and (int(number.group(1)), int(number.group(2))) >= (6, 30)
        chosen = os.environ.get("SKIM_CONDA_ENV") or os.environ.get("SKIM_ROOT_VERSION")
        if version.startswith("6.34") or (usable and not chosen):
            _ROOT_ON = ""
            if not version.startswith("6.34"):
                print(f"[알림] 켜져 있는 ROOT {version} 를 쓴다 ({shutil.which('root')})", flush=True)
        else:
            found = subprocess.run(["bash", f"{HOME}/config/root_env.sh"], capture_output=True, text=True)
            lines = [x for x in found.stdout.strip().splitlines() if x.strip()]
            if found.returncode != 0 or not lines:
                stop(f"ROOT 를 찾지 못했다 (config/root_env.sh)\n{found.stderr}")
            _ROOT_ON = lines[-1]
    return _ROOT_ON


def root_compiled(macro, call, build_dir):
    """컴파일해서 (.L x.C+) 도는 매크로의 명령. 매크로 폴더에서 실행한다."""
    return (f"root -l -b -q -e 'gSystem->SetBuildDir(\"{build_dir}\", kTRUE)' "
            f"-e '.L {os.path.basename(macro)}+' -e '{call}'")


def compile_macros(macros, build_dir, log):
    """여러 작업을 동시에 돌리기 전에 매크로를 한 번 컴파일한다. 오류가 있으면 멈춘다."""
    if DRY:
        return
    os.makedirs(build_dir, exist_ok=True)
    os.makedirs(os.path.dirname(log), exist_ok=True)
    open(log, "w").close()
    for macro in macros:
        command = f"root -l -b -q -e 'gSystem->SetBuildDir(\"{build_dir}\", kTRUE)' -e '.L {os.path.basename(macro)}+'"
        _execute(command, log, None, os.path.dirname(macro), append=True)
    text = open(log, errors="ignore").read()
    if "error:" in text or "Error in <ACLiC>" in text:
        stop(f"컴파일 실패: {log}")


# ---------------------------------------------------------------- 명령 실행
_CHILDREN = set()          # 지금 돌고 있는 자식 프로세스 (Ctrl-C 나 kill 을 받으면 모두 멈춘다)
_LOCK = threading.Lock()


def _stop_all(signum, frame):
    for process in list(_CHILDREN):
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except OSError:
            pass
    print(f"\n[멈춤] 신호 {signum}: 돌던 작업 {len(_CHILDREN)} 개를 멈췄다. 다시 실행하면 끝난 chunk 는 건너뛴다", flush=True)
    os._exit(130)


signal.signal(signal.SIGINT, _stop_all)
signal.signal(signal.SIGTERM, _stop_all)


def _execute(command, log, env, cwd, append=False):
    full_env = dict(os.environ)
    full_env["SKIM_HOME"] = HOME
    if env:
        full_env.update({k: str(v) for k, v in env.items()})
    prefix = root_on()
    shell_line = f"{prefix + ' && ' if prefix else ''}{command}"
    out = open(log, "a" if append else "w") if log else None
    process = subprocess.Popen(["bash", "-c", shell_line], cwd=cwd, env=full_env,
                               stdout=out or None, stderr=subprocess.STDOUT if out else None, start_new_session=True)
    with _LOCK:
        _CHILDREN.add(process)
    try:
        code = process.wait()
    finally:
        with _LOCK:
            _CHILDREN.discard(process)
        if out:
            out.close()
    return code


def run(command, log=None, env=None, cwd=None, append=False, quiet=False):
    """명령 하나를 찍고 실행한다. 돌려주는 값 = 종료 코드 (0 이 정상)."""
    if not quiet:
        env_text = " ".join(f"{k}={shlex.quote(str(v))}" for k, v in (env or {}).items())
        where = f"cd {cwd} && " if cwd else ""
        tail = f"   {'>>' if append else '>'} {log}" if log else ""
        print(f"[cmd] {where}{env_text + ' ' if env_text else ''}{command}{tail}", flush=True)
    if DRY:
        return 0
    if log:
        os.makedirs(os.path.dirname(log), exist_ok=True)
    return _execute(command, log, env, cwd, append)


def capture(command, cwd=None):
    """명령을 실행하고 출력 글을 돌려준다 (ROOT 를 켠 뒤). DRY 여도 실행한다 (읽기만 하는 명령에 쓴다)."""
    prefix = root_on()
    env = dict(os.environ)
    env["SKIM_HOME"] = HOME
    done = subprocess.run(["bash", "-c", f"{prefix + ' && ' if prefix else ''}{command}"], cwd=cwd, env=env, capture_output=True, text=True)
    return done.returncode, done.stdout + done.stderr


def run_together(jobs, max_jobs, label="작업"):
    """jobs = [함수, ...] 를 한 번에 max_jobs 개씩 돌린다. 열에 하나 끝날 때마다 진행을 찍는다.
    돌려주는 값 = 각 함수의 결과 목록 (순서대로)."""
    if not jobs:
        return []
    total, done, failed = len(jobs), [0], [0]
    step = max(1, total // 10)

    def wrapped(job):
        result = job()
        with _LOCK:
            done[0] += 1
            if result not in (0, None, True):
                failed[0] += 1
            if not DRY and (done[0] % step == 0 or done[0] == total):
                say(f"  {label} {done[0]} / {total} 끝남 (실패 {failed[0]})")
        return result

    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, int(max_jobs))) as pool:
        return list(pool.map(wrapped, jobs))


def grep(log, *words):
    """로그에서 이 낱말이 든 줄을 화면에 찍는다."""
    if DRY or not os.path.exists(log):
        return
    for line in open(log, errors="ignore"):
        if any(w in line for w in words):
            print("  " + line.rstrip()[:240], flush=True)


def write_settings(folder, title, values):
    """이 실행에 쓴 값을 결과 폴더의 settings_<title>.txt 에 적어 둔다."""
    if DRY:
        return
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, f"settings_{title}.txt"), "w") as handle:
        handle.write(f"# {datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S')}  {' '.join(sys.argv)}\n")
        for key, value in values.items():
            handle.write(f"{key} = {value!r}\n")
