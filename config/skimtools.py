"""run_skim.py 의 '수정할 필요 없는 곳': 조건 파일 쓰기, 입력을 chunk 로 나누기, 스킴 실행·합치기, 확인 표.

run_skim.py 맨 위 ('수정하는 곳') 의 값은 setup() 이 이 모듈의 같은 이름 (대문자) 으로 받아 온다.
계산은 macros/ 의 매크로가 한다. 여기는 매크로를 부르고 결과를 표로 찍는 일만 한다.

  setup(variables)   맨 위 값을 읽고 확인한다 (표본 이름, 조건 묶음의 오타)
  skim_one(sample)   표본 하나: 조건 파일 -> chunk 실행 -> 합치기
  check_one(sample)  표본 하나: CheckSkim.C 를 돌려 확인 표를 찍고 저장한다
  clean_work(sample) 끝난 표본의 작업 파일을 지운다 (KEEP_WORK = True 면 남긴다)

결과 폴더 output/<OUT_NAME>/ 에 남는 것은 스킴 파일과 check/ (확인 표, 그림) 뿐이다.
도는 동안만 쓰는 파일 (매크로를 컴파일한 결과, chunk, 조건 파일, 로그) 은 output/<OUT_NAME>/work/ 에 두고 끝나면 지운다.
스킴을 어떤 조건으로 만들었는지는 스킴 파일 안의 skimConfig 에 적혀 있다 (macros/ShowConfig.C 로 본다).
"""
import atexit
import fnmatch
import hashlib
import json
import os
import re
import shutil
import sys
import time

import runtools as T

HERE = T.HOME
MACROS = os.path.join(HERE, "macros")          # 매크로는 여기 있는 것을 그대로 쓴다 (복사하지 않는다)
CODE_HASH = ""
DONE_NOW = set()      # 이번 실행에서 스킴이 끝난 (또는 이미 있어 건너뛴) 표본
KEEP = set()          # 작업 파일을 남겨 둘 표본 (확인 매크로가 실패했거나 로그에 오류 줄이 있다)
TEMP = {}             # 표본 -> 확인이 만든 임시 파일 (SKIM=False 로 확인만 할 때 끝나면 지운다)
RUN3_ONLY = ("WRITE_GEN", "BRANCHES_DATA", "POLARIZATION", "EP_INDEX")
COMMON_KEYS = ("MASS_DATA", "MASS_MC", "SIGN", "QQ_PT", "QQ_ABSY_MAX", "VTXPROB_MIN", "MUON_MASK", "MU_NTRK_MIN", "MU_NPIX_MIN", "MU_DXY_MAX",
               "MU_DZ_MAX", "MU_ACC", "MU_ETA_MAX", "MU_ETA_SPLIT", "MU_PT_MID", "MU_PT_FWD", "ZVTX_MAX", "HIBIN", "RUN_RANGE", "EVT_TRIG_BITS",
               "QQ_TRIG_BITS", "MU_TRIG_BITS", "GEN_MATCH", "EXTRA_CUT")
EXTRA_NAMES = ("mass", "pt", "y", "pt1", "eta1", "pt2", "eta2", "vtxProb", "ctau", "ctauErr", "ctau3D", "ctauErr3D", "zVtx", "hiBin")   # skim_cuts.hxx 의 kExtraNames
EXTRA_FUNCTIONS = ("abs", "fabs", "sqrt", "min", "max", "pow", "exp", "log")
TOP_NAMES = ("SAMPLES", "OUT_NAME", "OUT_DIR", "OVERWRITE", "RUN3_PB", "RUN3_PP", "RUN2_PB", "RUN2_PP", "JOBS", "CHUNK_EVENTS", "TEST_EVENTS",
             "KEEP_CHUNKS", "KEEP_WORK", "SKIM", "CHECK", "CHECK_DUPLICATES", "DROP_DUPLICATES")
OPTIONAL = {"KEEP_WORK": False}     # run_skim.py 에 없어도 되는 이름과 그 기본값


# =====================================================================================================================
#  값 읽기
# =====================================================================================================================
def setup(variables):
    """run_skim.py 맨 위의 값을 이 모듈로 받아 오고, 표본 이름과 조건 묶음을 확인한다. 돌려주는 값 = 돌릴 표본 목록."""
    g = globals()
    for name in TOP_NAMES:
        g[name] = variables.get(name, OPTIONAL[name]) if name in OPTIONAL else variables[name]
    g["PATHS"] = T.load_paths(T.absolute("config/paths.conf"))
    T.ROOT_SETUP = " ".join(PATHS.get("ROOT_SETUP", []))
    g["OUT"] = os.path.join(T.absolute(OUT_DIR), str(OUT_NAME))
    g["WORK"] = os.path.join(OUT, "work")    # 도는 동안만 쓰는 파일 (컴파일 결과, chunk, 조건 파일, 로그). 끝나면 지운다 (KEEP_WORK = True 면 남긴다)
    g["BUILD"] = os.path.join(WORK, "build", time.strftime("%y%m%d_%H%M%S") + f"_{os.getpid()}")   # 실행마다 따로 (동시에 돌려도 섞이지 않는다)
    g["BLOCKS"] = {"Run3_PbPb": ("RUN3_PB", RUN3_PB), "Run3_pp": ("RUN3_PP", RUN3_PP), "Run2_PbPb": ("RUN2_PB", RUN2_PB), "Run2_pp": ("RUN2_PP", RUN2_PP)}
    g["ALL_SAMPLES"] = [name for name in PATHS if name.startswith(("Run2_", "Run3_"))]
    for block_name, block in BLOCKS.values():
        check_block(block_name, block)
    chosen = pick_samples(SAMPLES)
    T.section("run_skim.py")
    print(f"  표본 {len(chosen)} 개: {', '.join(chosen)}")
    T.show("[입력] 표본 목록", T.absolute("config/paths.conf"), must_exist=True)
    T.show("[출력] 폴더", OUT)
    print(f"  SKIM={SKIM}  CHECK={CHECK}  JOBS={JOBS}  CHUNK_EVENTS={CHUNK_EVENTS}  TEST_EVENTS={TEST_EVENTS}  OVERWRITE={OVERWRITE}  KEEP_WORK={KEEP_WORK}")
    T.write_settings(WORK, "skim", dict({name: g[name] for name in TOP_NAMES}, SAMPLES=chosen))
    atexit.register(clean_end, False)          # 중간에 멈춰도 (T.stop) 이번 실행의 컴파일 결과와 빈 작업 폴더는 지운다
    return chosen


def code_hash():
    """스킴의 내용을 정하는 코드 (macros/SkimRun*.C 와 macros/include/) 의 sha1 앞 12 자. 확인·합치기 매크로는 넣지 않는다."""
    names = sorted(os.path.join(root, f)[len(MACROS) + 1:] for root, _, files in os.walk(MACROS) for f in files if f.endswith((".C", ".hxx", ".h")))
    digest = hashlib.sha1()
    for name in names:
        if name.startswith(("SkimRun", "include" + os.sep)):
            digest.update(name.encode() + b"\0" + open(os.path.join(MACROS, name), "rb").read())
    return digest.hexdigest()[:12]


def prepare_code():
    """시작할 때의 코드 sha1 을 적어 둔다. 매크로는 macros/ 에 있는 것을 그대로 컴파일해서 쓴다 (복사하거나 바꾸지 않는다).
    컴파일 결과 (.so 등) 만 이번 실행의 폴더 output/<이름>/work/build/<시각>_<번호>/ 에 생기고 끝나면 지워진다. 한 실행에서 한 번만 한다."""
    global CODE_HASH
    if CODE_HASH:
        return
    CODE_HASH = code_hash()
    if T.DRY:
        return
    parent = os.path.dirname(BUILD)
    if os.path.isdir(parent):                      # 이틀 넘은 옛 컴파일 폴더는 지운다
        for old in os.listdir(parent):
            path = os.path.join(parent, old)
            if os.path.isdir(path) and time.time() - os.path.getmtime(path) > 2 * 86400:
                shutil.rmtree(path, ignore_errors=True)


def finish(failed, summaries):
    """마지막 요약 표를 찍고 종료 코드를 돌려준다 (스킴이 실패한 표본이 있으면 1)."""
    T.section("끝")
    if summaries:
        print(T.table(["표본", "크기", "읽은 사건", "저장된 후보", "확인 결과"],
                      [[s["sample"], s.get("size", "-"), num(s.get("events", 0)), num(s.get("candidates", 0)), s["verdict"]] for s in summaries], right=(1, 2, 3)))
        print(f"  확인 표: {OUT}/check/<표본>.txt   (맨 끝에 그 스킴을 만든 조건과 입력이 적혀 있다)")
    clean_end()
    T.say(f"run_skim.py 끝 (스킴 실패: {failed if failed else '없음'})   결과 {OUT}")
    return 1 if failed else 0


# =====================================================================================================================
#  조건 파일, 작업 나누기
# =====================================================================================================================
def num(value):
    return f"{int(value):,}"


def size_text(n_bytes):
    return f"{n_bytes / 1e9:.2f} GB" if n_bytes >= 1e9 else f"{n_bytes / 1e6:.1f} MB"


def pick_samples(patterns):
    """SAMPLES 의 이름·패턴을 paths.conf 의 표본 이름으로 푼다."""
    if isinstance(patterns, str):
        patterns = [p.strip() for p in patterns.split(",") if p.strip()]
    picked = []
    for pattern in patterns:
        found = ALL_SAMPLES if pattern == "all" else [s for s in ALL_SAMPLES if fnmatch.fnmatchcase(s, pattern)]
        if not found:
            T.stop(f"paths.conf 에 없는 표본: {pattern}\n        있는 이름: " + ", ".join(ALL_SAMPLES))
        picked += [s for s in found if s not in picked]
    return picked


def block_of(sample):
    for prefix, (name, block) in BLOCKS.items():
        if sample.startswith(prefix):
            return name, block
    T.stop(f"표본 이름은 Run2_pp, Run2_PbPb, Run3_pp, Run3_PbPb 중 하나로 시작해야 한다: {sample}")


def check_block(name, block):
    """조건 묶음의 이름과 값이 맞는지 본다 (오타를 일찍 잡는다)."""
    wanted = set(COMMON_KEYS) | (set(RUN3_ONLY) if name.startswith("RUN3") else set())
    extra, missing = sorted(set(block) - wanted), sorted(wanted - set(block))
    if extra or missing:
        T.stop(f"조건 묶음 {name}: 모르는 이름 {extra}, 빠진 이름 {missing}")

    def pair(key):
        value = block[key]
        if value is not None and not (isinstance(value, (list, tuple)) and len(value) == 2 and float(value[0]) < float(value[1])):
            T.stop(f"{name}.{key} 는 None 또는 [하한, 상한] 이어야 한다: {value!r}")

    for key in ("MASS_DATA", "MASS_MC", "QQ_PT", "HIBIN"):
        pair(key)
    if str(block["SIGN"]).upper() not in ("OS", "SS", "ALL"):
        T.stop(f'{name}.SIGN 은 "OS", "SS", "ALL" 중 하나: {block["SIGN"]!r}')
    if str(block["MU_ACC"]).lower() not in ("step", "lowpt", "run2", "none"):
        T.stop(f'{name}.MU_ACC 는 "step", "lowpt", "run2", "none" 중 하나: {block["MU_ACC"]!r}')
    if name.startswith("RUN3") and str(block["BRANCHES_DATA"]).lower() not in ("slim", "full"):
        T.stop(f'{name}.BRANCHES_DATA 는 "slim", "full" 중 하나: {block["BRANCHES_DATA"]!r}')
    for key in ("EVT_TRIG_BITS", "QQ_TRIG_BITS", "MU_TRIG_BITS"):
        value = block[key]
        if value is not None and not (isinstance(value, (list, tuple)) and all(isinstance(b, int) and 0 <= b < 64 for b in value)):
            T.stop(f"{name}.{key} 는 None 또는 bit 번호 목록이어야 한다 (예 [24, 25, 26]): {value!r}")
    run_range = block["RUN_RANGE"]
    ranges = list(run_range.values()) if isinstance(run_range, dict) else [run_range]
    if any(r is not None and not (isinstance(r, (list, tuple)) and len(r) == 2) for r in ranges):
        T.stop(f"{name}.RUN_RANGE 는 None, [처음, 끝], 또는 {{'파일 이름의 일부': [처음, 끝]}} 이어야 한다: {run_range!r}")
    cut = block["EXTRA_CUT"]
    if cut is not None and (not isinstance(cut, str) or any(ch in cut for ch in "#\n\"';")):
        T.stop(f"{name}.EXTRA_CUT 는 따옴표, #, ; 이 없는 한 줄의 식이어야 한다: {cut!r}")
    if cut:
        unknown = sorted({w for w in re.findall(r"[A-Za-z_][A-Za-z0-9_]*", cut) if w not in EXTRA_NAMES + EXTRA_FUNCTIONS})
        if unknown:
            T.stop(f"{name}.EXTRA_CUT 에 모르는 이름이 있다: {', '.join(unknown)}\n        쓸 수 있는 이름: {' '.join(EXTRA_NAMES)}\n"
                   f"        쓸 수 있는 함수: {' '.join(EXTRA_FUNCTIONS)}")


def text_of(value):
    """조건 값을 조건 파일에 쓰는 글로: None -> none, 목록 -> 띄어 쓴 값, True/False -> 1/0."""
    if value is None:
        return "none"
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, (list, tuple)):
        return " ".join(f"{v:g}" if isinstance(v, float) else str(v) for v in value) if value else "none"
    return f"{value:g}" if isinstance(value, float) else str(value)


def run_range_of(block, input_file):
    """이 입력 파일에 쓸 run 범위와 그 꼬리표 (RUN_RANGE 가 파일마다 다를 때의 조건 파일 이름)."""
    run_range = block["RUN_RANGE"]
    if not isinstance(run_range, dict):
        return run_range, ""
    for text, value in run_range.items():
        if input_file and text in os.path.basename(input_file):
            return value, re.sub(r"[^A-Za-z0-9]+", "", text)
    return None, ""


def cuts_text(sample, input_file=None):
    """한 표본 (의 한 입력 파일) 에 쓰는 조건 파일의 내용."""
    block_name, block = block_of(sample)
    is_mc, is_pb, is_run3 = "_MC_" in sample, "PbPb" in sample, sample.startswith("Run3")
    run_range, tag = run_range_of(block, input_file)
    values = [
        ("IS_MC", is_mc), ("IS_PBPB", is_pb),
        ("RUN_RANGE", None if is_mc else run_range),
        ("EVT_TRIG_BITS", block["EVT_TRIG_BITS"]), ("ZVTX_MAX", block["ZVTX_MAX"]), ("HIBIN", block["HIBIN"] if is_pb else None),
        ("MASS", block["MASS_MC"] if is_mc else block["MASS_DATA"]), ("SIGN", str(block["SIGN"]).upper()),
        ("QQ_PT", block["QQ_PT"]), ("QQ_ABSY_MAX", block["QQ_ABSY_MAX"]), ("VTXPROB_MIN", block["VTXPROB_MIN"]),
        ("QQ_TRIG_BITS", block["QQ_TRIG_BITS"]), ("MU_TRIG_BITS", block["MU_TRIG_BITS"]),
        ("MUON_MASK", block["MUON_MASK"] or 0), ("MU_NTRK_MIN", block["MU_NTRK_MIN"]), ("MU_NPIX_MIN", block["MU_NPIX_MIN"]),
        ("MU_DXY_MAX", block["MU_DXY_MAX"]), ("MU_DZ_MAX", block["MU_DZ_MAX"]),
        ("MU_ACC", str(block["MU_ACC"]).lower()), ("MU_ETA_MAX", block["MU_ETA_MAX"]), ("MU_ETA_SPLIT", block["MU_ETA_SPLIT"]),
        ("MU_PT_MID", block["MU_PT_MID"]), ("MU_PT_FWD", block["MU_PT_FWD"]),
        ("GEN_MATCH", bool(block["GEN_MATCH"]) and is_mc),
        ("WRITE_GEN", bool(block.get("WRITE_GEN", False)) and is_mc and is_run3),
        ("BRANCHES", "full" if (is_mc or not is_run3) else str(block["BRANCHES_DATA"]).lower()),
        ("POLARIZATION", bool(block.get("POLARIZATION", False)) and is_run3), ("EP_INDEX", block.get("EP_INDEX", -1)),
        ("EXTRA_CUT", block["EXTRA_CUT"]),
    ]
    head = f"# {sample} 의 스킴 조건 (run_skim.py 의 {block_name} 에서).  뜻: macros/include/skim_cuts.hxx\n"
    return head + "".join(f"{key:<14} = {text_of(value)}\n" for key, value in values), tag


def count_entries(files):
    """OniaTree 마다 사건 수. 한 번 센 값은 output/entries_cache.txt 에 적어 두고 (크기·시각이 같으면) 다시 세지 않는다."""
    cache_path = os.path.join(T.absolute(OUT_DIR), "entries_cache.txt")
    cache = {}
    if os.path.exists(cache_path):
        for line in open(cache_path):
            parts = line.rstrip("\n").split(" ", 3)
            if len(parts) == 4:
                cache[parts[3]] = (int(parts[0]), int(parts[1]), int(parts[2]))
    stamp = {f: (os.path.getsize(f), int(os.path.getmtime(f))) for f in files}
    todo = [f for f in files if f not in cache or cache[f][1:] != stamp[f]]
    if todo:
        T.say(f"  사건 수 세기: {len(todo)} 파일")
        os.makedirs(os.path.dirname(cache_path), exist_ok=True)
        list_file = os.path.join(os.path.dirname(cache_path), f".count_list_{os.getpid()}.txt")
        open(list_file, "w").write("\n".join(todo) + "\n")
        code, text = T.capture(f"root -l -b -q 'CountEntries.C(\"{list_file}\")'", cwd=MACROS)
        os.remove(list_file)
        for line in text.splitlines():
            match = re.match(r"^ENTRIES (-?\d+) (.+)$", line)
            if match:
                cache[match.group(2)] = (int(match.group(1)),) + stamp[match.group(2)]
        missing = [f for f in todo if f not in cache]
        if missing:
            T.stop(f"사건 수를 세지 못했다 ({len(missing)} 파일). 첫 파일: {missing[0]}\n{text[-600:]}")
        os.makedirs(os.path.dirname(cache_path), exist_ok=True)
        with open(cache_path, "w") as handle:
            for path, (n, size, mtime) in sorted(cache.items()):
                handle.write(f"{n} {size} {mtime} {path}\n")
    return [cache[f][0] for f in files]


def make_jobs(files, entries):
    """입력 파일을 CHUNK_EVENTS 사건씩 자른 작업 목록 [(파일 번호, 처음, 끝), ...].  TEST_EVENTS 가 있으면 앞에서 그만큼만."""
    jobs, budget = [], (int(TEST_EVENTS) if TEST_EVENTS else None)
    for index, n in enumerate(entries):
        start = 0
        while start < n:
            end = min(n, start + int(CHUNK_EVENTS))
            if budget is not None:
                end = min(end, start + budget)
            jobs.append((index, start, end))
            if budget is not None:
                budget -= end - start
                if budget <= 0:
                    return jobs
            start = end
    return jobs


def chunk_name(job):
    return f"f{job[0]:04d}_{job[1]}_{job[2]}"


DONE = re.compile(r"\] done: (\d+) events -> (\d+) candidates(?:, (\d+) gen dimuons)?(?: in (\d+) events)?")


def chunk_result(log):
    """chunk 로그의 마지막 'done:' 줄 -> (사건, 후보, gen dimuon, 저장된 사건). 없으면 None."""
    if not os.path.exists(log):
        return None
    found = None
    for line in open(log, errors="ignore"):
        match = DONE.search(line)
        if match:
            found = tuple(int(x) if x else 0 for x in match.groups())
    return found


def log_errors(folder):
    """로그에서 ROOT 오류 줄을 센다. 돌려주는 값 = (줄 수, 앞의 몇 줄)."""
    lines = []
    if os.path.isdir(folder):
        for name in sorted(os.listdir(folder)):
            if name.endswith(".log"):
                for line in open(os.path.join(folder, name), errors="ignore"):
                    if re.search(r"Error in <|\*\*\* Break|segmentation violation|bad_alloc|SysError|\[멈춤\]|\[cuts\]", line):
                        lines.append(f"{name}: {line.strip()[:160]}")
    return len(lines), lines[:5]


# =====================================================================================================================
#  스킴 파일 안의 기록 (skimConfig), 작업 파일 지우기
# =====================================================================================================================
def stored_config(final):
    """스킴 파일 안에 적힌 기록 (skimConfig: 만든 때, 입력, 조건) 의 글. 읽지 못하면 None.  손으로 보려면 macros/ShowConfig.C"""
    code, text = T.capture(f"root -l -b -q 'ShowConfig.C(\"{final}\")'", cwd=MACROS)
    match = re.search(r"^---- skimConfig 시작[^\n]*\n(.*?)\n?---- skimConfig 끝", text, re.S | re.M)
    return match.group(1) if match else None


def config_blocks(config):
    """skimConfig 글 -> (머리말, [조건 묶음 글, ...]).  run_skim.py 가 쓴 것은 '# ---- 입력' 줄로 묶음이 나뉜다. 손으로 만든 스킴은 조건 파일 그대로다."""
    parts = re.split(r"^# ---- 입력[^\n]*\n", config or "", flags=re.M)
    if len(parts) == 1:
        return "", ([parts[0]] if "=" in parts[0] else [])
    return parts[0], parts[1:]


def cuts_from_config(config):
    """확인에 쓸 조건 파일의 글. 묶음이 여럿이면 (입력 파일마다 run 범위가 다른 표본) 첫 묶음에서 run 범위를 뺀다."""
    _, blocks = config_blocks(config)
    if not blocks:
        return ""
    text = blocks[0].strip("\n") + "\n"
    if len(blocks) > 1:
        text = re.sub(r"^RUN_RANGE\s*=.*$", "RUN_RANGE      = none", text, flags=re.M)
    return text


def summary_from_config(config):
    """skimConfig 의 머리말에서 확인 표에 쓰는 값을 되살린다 (작업 파일이 지워진 뒤 다시 확인할 때). 손으로 만든 스킴이면 빈 dict."""
    head, _ = config_blocks(config)
    inputs = re.search(r"^# 입력 (\d+) 파일, (\d+) 사건 \(돌린 사건 (\d+)\)", head, re.M)
    if not inputs:
        return {}
    files = re.findall(r"^#\s+(\d+)\s+(/.*?)(   \(열 수 없어 건너뜀\))?$", head, re.M)
    test = re.search(r"TEST_EVENTS (\d+)", head.split("\n", 1)[0])
    dropped = re.search(r"^# 중복 사건 제거: 후보 (\d+) 개, (?:줄|사건) (\d+) 개", head, re.M)
    return dict(n_inputs=int(inputs.group(1)), events_inputs=int(inputs.group(2)), events_requested=int(inputs.group(3)),
                test_events=int(test.group(1)) if test else 0, unreadable=[path for _, path, bad in files if bad],
                n_empty=sum(1 for n, _, bad in files if int(n) == 0 and not bad),
                dropped_duplicates=dict(candidates=int(dropped.group(1)), rows=int(dropped.group(2))) if dropped else None)


def alive(pid):
    """그 번호의 프로세스가 돌고 있는가."""
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    return True


def clean_work(sample):
    """끝난 표본의 작업 파일 (chunk 기록, 로그, 조건 파일) 을 지운다.
    남기는 경우: KEEP_WORK 또는 KEEP_CHUNKS 가 True, 확인 매크로가 실패했거나 로그에 오류 줄이 있을 때."""
    if T.DRY or KEEP_WORK or KEEP_CHUNKS or sample in KEEP:
        return
    paths = list(TEMP.get(sample, []))                         # 확인만 한 표본 (SKIM=False): 그 확인이 만든 임시 파일만
    if sample in DONE_NOW:                                     # 이번 실행에서 스킴이 끝난 표본: 그 표본의 작업 파일 전부
        paths = [os.path.join(WORK, "chunks", sample), os.path.join(WORK, "logs", sample)]
        conditions = os.path.join(WORK, "conditions")
        if os.path.isdir(conditions):
            paths += [os.path.join(conditions, name) for name in os.listdir(conditions) if name.startswith(sample + ".")]
    for path in paths:
        if os.path.isdir(path):
            shutil.rmtree(path, ignore_errors=True)
        elif os.path.exists(path):
            os.remove(path)


def clean_end(notice=True):
    """실행이 끝날 때: 이번 실행의 컴파일 결과 (와 이미 죽은 실행이 남긴 것) 를 지우고, 비어 있는 작업 폴더를 지운다.
    finish() 가 부르고, 중간에 멈춘 경우 (T.stop) 를 위해 프로그램이 끝날 때 한 번 더 불린다."""
    if T.DRY or KEEP_WORK or not os.path.isdir(WORK):
        return
    builds = os.path.join(WORK, "build")
    if os.path.isdir(builds):
        for name in os.listdir(builds):
            pid = name.rsplit("_", 1)[-1]
            if name == os.path.basename(BUILD) or (pid.isdigit() and not alive(int(pid))):
                shutil.rmtree(os.path.join(builds, name), ignore_errors=True)
    for sub in ("build", "chunks", "logs", "conditions"):
        try:
            os.rmdir(os.path.join(WORK, sub))                  # 비어 있을 때만 지워진다
        except OSError:
            pass
    left = [name for name in os.listdir(WORK) if name != "settings_skim.txt"]
    if not left:                                               # 남은 작업 파일이 없으면 폴더째 지운다
        shutil.rmtree(WORK, ignore_errors=True)
        try:
            os.rmdir(OUT)                                      # 결과가 하나도 없으면 (시작하자마자 멈춘 실행) 빈 결과 폴더도 지운다
        except OSError:
            pass
    elif notice:
        print(f"  작업 파일이 남아 있다: {WORK}\n"
              "    (실패한 표본, 남기기로 한 표본 (KEEP_WORK, KEEP_CHUNKS), 또는 같은 폴더에서 아직 돌고 있는 다른 실행의 것이다.\n"
              "     실패한 표본은 같은 명령으로 다시 실행하면 이어서 하고, 끝나면 지워진다)", flush=True)


# =====================================================================================================================
#  스킴: chunk 실행 + 합치기
# =====================================================================================================================
def skim_one(sample):
    """표본 하나를 스킴한다. 돌려주는 값 = 성공하면 True."""
    prepare_code()
    is_run3 = sample.startswith("Run3")
    macro = os.path.join(MACROS, "SkimRun3.C" if is_run3 else "SkimRun2.C")
    function = "SkimRun3" if is_run3 else "SkimRun2"
    final = os.path.join(OUT, f"OniaSkim_{sample}_{OUT_NAME}.root")
    chunk_dir, log_dir = os.path.join(WORK, "chunks", sample), os.path.join(WORK, "logs", sample)
    T.section(f"스킴  {sample}")

    files = T.expand(PATHS[sample])
    if not files:
        T.stop(f"입력 파일이 없다: {sample} = {PATHS[sample]}")
    entries = count_entries(files)
    unreadable = [f for f, n in zip(files, entries) if n < 0]      # 깨졌거나 hionia/myTree 가 없는 파일: 건너뛰고 확인 표에 적는다
    if len(unreadable) == len(files):
        T.stop(f"열 수 있는 입력이 하나도 없다 (hionia/myTree 없음): {files[0]}")
    entries = [max(n, 0) for n in entries]
    jobs = make_jobs(files, entries)
    requested = sum(end - start for _, start, end in jobs)
    T.show("[입력] OniaTree", f"{len(files)} 파일, {num(sum(entries))} 사건   (첫 파일 {files[0]})")
    if unreadable:
        print(f"  [주의] 열 수 없는 입력 {len(unreadable)} 파일은 건너뛴다 (잘린 파일이거나 hionia/myTree 가 없다):")
        for path in unreadable[:5]:
            print(f"         {path}")
    if TEST_EVENTS:
        print(f"  [시험] 앞 {num(requested)} 사건만 돌린다 (TEST_EVENTS = {TEST_EVENTS})")
    T.show("[출력] 스킴", final)

    # 조건 파일의 내용: 보통 하나. RUN_RANGE 가 입력 파일마다 다르면 그 수만큼
    cuts_files, config_text = {}, ""
    default_text, _ = cuts_text(sample)
    default_path = os.path.join(WORK, "conditions", f"{sample}.cuts")
    texts = {default_path: default_text}
    for index, path in enumerate(files):
        text, tag = cuts_text(sample, path)
        cuts_files[index] = os.path.join(WORK, "conditions", f"{sample}.{tag}.cuts") if tag else default_path
        texts[cuts_files[index]] = text
    for path, text in texts.items():
        used = [os.path.basename(f) for i, f in enumerate(files) if cuts_files[i] == path]
        if used:
            config_text += f"# ---- 입력 {len(used)} 파일: {', '.join(used[:3])}{' ...' if len(used) > 3 else ''}\n{text}\n"
    print("  [조건] 아래 값 (스킴 파일 안의 skimConfig 에 적힌다)"
          + (f"   (+ run 범위가 다른 입력용 조건 {len(set(cuts_files.values()) - {default_path})} 개)" if len(set(cuts_files.values())) > 1 else ""))
    for line in default_text.splitlines()[1:]:
        print("      " + line)

    # 앞 실행과 맞춰 보기.
    #   content = 스킴의 내용을 정하는 것 (조건, 입력, 매크로 코드, TEST_EVENTS, DROP_DUPLICATES). 그 sha1 을 스킴 파일 안의 skimConfig 에 적어 둔다
    #   plan    = content + chunk 나누기. 멈춘 실행을 이어서 할 때 작업 폴더의 plan.txt 와 맞춰 본다
    drop_duplicates = bool(DROP_DUPLICATES) and "_MC_" not in sample          # 중복 사건 제거는 데이터만
    content = (f"TEST_EVENTS {TEST_EVENTS}\nCODE {CODE_HASH}\nDROP_DUPLICATES {drop_duplicates}\n"
               + "".join(f"{n} {path}\n" for path, n in zip(files, entries)) + config_text)
    content_hash = hashlib.sha1(content.encode()).hexdigest()[:16]
    plan = content + "".join(f"{chunk_name(j)} {files[j[0]]}\n" for j in jobs)
    plan_file, summary_file = os.path.join(chunk_dir, "plan.txt"), os.path.join(log_dir, "summary.json")
    if not T.DRY:
        same_plan = os.path.exists(plan_file) and open(plan_file).read() == plan
        if OVERWRITE:
            for path in (chunk_dir, log_dir):
                shutil.rmtree(path, ignore_errors=True)
            if os.path.exists(final):
                os.remove(final)
        elif os.path.exists(final) and not os.path.exists(plan_file):      # 끝난 스킴 (작업 파일은 지워졌다): 스킴 파일 안의 기록과 맞춰 본다
            record = re.search(r"^# 내용 기록 ([0-9a-f]+)", stored_config(final) or "", re.M)
            if record and record.group(1) == content_hash:
                T.say(f"이미 같은 조건으로 만든 스킴이 있어 건너뛴다: {final}   (다시 만들려면 OVERWRITE=True)")
                DONE_NOW.add(sample)
                return True
            reason = ("조건·입력·매크로 코드 중 하나가 지금과 다르다" if record
                      else "어떤 조건으로 만들었는지의 기록이 없다 (손으로 만들었거나 예전 판의 run_skim.py 로 만든 파일)")
            T.stop(f"이미 스킴 파일이 있는데 {reason}: {final}\n"
                   "        다시 만들려면 OVERWRITE=True, 따로 저장하려면 OUT_NAME 을 바꾼다, 확인 표만 다시 보려면 SKIM=False")
        elif os.path.exists(final) and os.path.exists(summary_file):       # 끝까지 만들었고 작업 파일이 남아 있다 (KEEP_WORK 로 남긴 경우 등)
            if same_plan:
                T.say(f"이미 같은 조건으로 만든 스킴이 있어 건너뛴다: {final}   (다시 만들려면 OVERWRITE=True)")
                DONE_NOW.add(sample)
                return True
            T.stop(f"이미 스킴이 있는데 조건·입력·chunk 나누기·매크로 코드 중 하나가 지금과 다르다: {final}\n"
                   "        다시 만들려면 OVERWRITE=True, 따로 저장하려면 OUT_NAME 을 바꾼다, 확인 표만 다시 보려면 SKIM=False")
        elif os.path.exists(plan_file) and not same_plan:                   # 멈춘 실행이 있는데 내용이 다르다
            T.stop(f"앞에서 멈춘 실행과 조건·입력·chunk 나누기·매크로 코드 중 하나가 다르다: {chunk_dir}\n"
                   "        처음부터 다시 하려면 OVERWRITE=True, 따로 저장하려면 OUT_NAME 을 바꾼다")
        elif os.path.exists(final):
            print("  합치다가 멈춘 스킴 파일이 있어 지우고 다시 합친다")     # summary.json 은 합치기가 끝나야 생긴다
            os.remove(final)
        for folder in (chunk_dir, log_dir, os.path.join(WORK, "conditions")):
            os.makedirs(folder, exist_ok=True)
        for path, text in texts.items():
            if path == default_path or path in cuts_files.values():
                open(path, "w").write(text)
        open(plan_file, "w").write(plan)
        T.compile_macros([macro, os.path.join(MACROS, "MergeSkim.C")] + ([os.path.join(MACROS, "DropDuplicates.C")] if drop_duplicates else []),
                         BUILD, os.path.join(log_dir, "compile.log"))

    def command(job):
        call = f'{function}("{files[job[0]]}", "{chunk_dir}/{chunk_name(job)}.root", {job[1]}, {job[2]}, "{cuts_files[job[0]]}")'
        return T.root_compiled(macro, call, BUILD)

    def finished(job):
        return os.path.exists(f"{chunk_dir}/{chunk_name(job)}.root") and chunk_result(f"{log_dir}/{chunk_name(job)}.log") is not None

    todo = [job for job in jobs if T.DRY or not finished(job)]
    T.say(f"chunk {len(jobs)} 개 (사건 {num(CHUNK_EVENTS)} 개씩), 돌릴 것 {len(todo)} 개, 동시에 {JOBS} 개")
    if len(todo) < len(jobs):
        print(f"  이미 끝난 chunk {len(jobs) - len(todo)} 개는 건너뛴다")
    if todo:
        print(f"[cmd] cd {MACROS} && {command(todo[0])}   > {log_dir}/{chunk_name(todo[0])}.log")
        if len(todo) > 1:
            print(f"      ... 같은 꼴의 명령 {len(todo) - 1} 개 더 (입력 파일과 사건 범위만 다르다)")
    started = time.time()
    T.run_together([lambda job=job: T.run(command(job), log=f"{log_dir}/{chunk_name(job)}.log", cwd=MACROS, quiet=True) for job in todo],
                   JOBS, label="chunk")

    # 합치기
    list_file, config_file = os.path.join(chunk_dir, "merge_list.txt"), os.path.join(WORK, "conditions", f"{sample}.config.txt")
    merge = T.root_compiled(os.path.join(MACROS, "MergeSkim.C"), f'MergeSkim("{list_file}", "{final}", "{config_file}")', BUILD)
    dedup = T.root_compiled(os.path.join(MACROS, "DropDuplicates.C"), f'DropDuplicates("{list_file}")', BUILD)
    if T.DRY:
        if drop_duplicates:
            print(f"[cmd] cd {MACROS} && {dedup}   > {log_dir}/duplicates.log")
        print(f"[cmd] cd {MACROS} && {merge}   > {log_dir}/merge.log")
        return True
    results = {job: chunk_result(f"{log_dir}/{chunk_name(job)}.log") for job in jobs}
    failed = [job for job in jobs if results[job] is None or not os.path.exists(f"{chunk_dir}/{chunk_name(job)}.root")]
    if failed:
        T.say(f"실패한 chunk {len(failed)} 개. 합치지 않는다. 고친 뒤 같은 명령으로 다시 실행하면 실패한 chunk 만 다시 돈다")
        for job in failed[:3]:
            log = f"{log_dir}/{chunk_name(job)}.log"
            print(f"  --- {log} 의 끝")
            for line in (open(log, errors="ignore").read().splitlines()[-8:] if os.path.exists(log) else []):
                print("      " + line[:220])
        return False
    if code_hash() != CODE_HASH:                                           # 도는 동안 스킴 코드가 바뀌었다: chunk 마다 다른 코드로 만들어졌을 수 있다
        T.say("도는 동안 macros/ 의 스킴 코드 (SkimRun*.C, include/) 가 바뀌었다. chunk 들이 서로 다른 코드로 만들어졌을 수 있어 합치지 않는다.\n"
              "        OVERWRITE=True 로 처음부터 다시 돌린다 (도는 동안에는 그 파일들을 고치지 않는다)")
        return False
    header = (f"# {sample}   만든 때 {time.strftime('%Y-%m-%d %H:%M')}   저장 이름 {OUT_NAME}" + (f"   TEST_EVENTS {TEST_EVENTS}" if TEST_EVENTS else "") + "\n"
              f"# 코드 {HERE}/macros (sha1 {CODE_HASH})\n"
              f"# 내용 기록 {content_hash}   (조건·입력·코드에서 만든 값. run_skim.py 가 같은 스킴인지 볼 때 쓴다)\n"
              f"# 입력 {len(files)} 파일, {sum(entries)} 사건 (돌린 사건 {requested})\n"
              + "".join(f"#   {n:>12}  {path}{'   (열 수 없어 건너뜀)' if path in unreadable else ''}\n" for path, n in zip(files, entries)))
    open(list_file, "w").write("".join(f"{chunk_dir}/{chunk_name(job)}.root\n" for job in jobs))
    sums = [sum(results[job][i] for job in jobs) for i in range(4)]       # 사건, 후보, gen dimuon, 저장된 사건
    rows_expected, dropped = (sums[1] if is_run3 else sums[3]), None
    if drop_duplicates:                                                    # 합치기 전에 두 번 들어 있는 사건의 둘째부터를 지운다
        T.run(dedup, log=f"{log_dir}/duplicates.log", cwd=MACROS)
        text = open(f"{log_dir}/duplicates.log", errors="ignore").read()
        after = re.search(r"^AFTER (\d+) (\d+)$", text, re.M)
        if not after:
            T.say(f"중복 사건 제거가 끝나지 않았다. {log_dir}/duplicates.log 를 본다 (chunk 는 남겨 둔다)")
            return False
        rows_after, cands_after = int(after.group(1)), int(after.group(2))
        dropped = dict(candidates=sums[1] - cands_after, rows=rows_expected - rows_after)
        T.say(f"중복 사건 제거: 후보 {num(dropped['candidates'])} 개 ({'줄' if is_run3 else '사건'} {num(dropped['rows'])} 개) 를 뺐다")
        rows_expected = rows_after
        sums[1] = cands_after
        if not is_run3:
            sums[3] = rows_after
        header += f"# 중복 사건 제거: 후보 {dropped['candidates']} 개, {'줄' if is_run3 else '사건'} {dropped['rows']} 개를 뺐다\n"
    open(config_file, "w").write(header + "\n" + config_text)             # 합친 스킴 파일 안의 skimConfig 가 된다
    T.run(merge, log=f"{log_dir}/merge.log", cwd=MACROS)
    merged = {m.group(1): int(m.group(2)) for m in re.finditer(r"^MERGED (\S+) (\d+)$", open(f"{log_dir}/merge.log", errors="ignore").read(), re.M)}
    rows_merged = merged.get("skimOnia" if is_run3 else "mmepevt", -1)
    summary = dict(sample=sample, final=final, n_inputs=len(files), n_chunks=len(jobs), events_inputs=sum(entries), events_requested=requested,
                   chunk_events=sums[0], chunk_candidates=sums[1], chunk_gen=sums[2], chunk_stored_events=sums[3], merged=merged,
                   seconds=int(time.time() - started), test_events=int(TEST_EVENTS or 0), unreadable=unreadable, dropped_duplicates=dropped,
                   n_empty=sum(1 for n in entries if n == 0) - len(unreadable))
    if rows_merged != rows_expected:
        T.say(f"합친 파일의 줄 수 {rows_merged} 가 chunk 로그의 합 {rows_expected} 과 다르다. {log_dir}/merge.log 를 본다 (chunk 는 남겨 둔다)")
        return False
    json.dump(summary, open(summary_file, "w"), indent=1)
    if not KEEP_CHUNKS:
        for job in jobs:
            os.remove(f"{chunk_dir}/{chunk_name(job)}.root")
    T.say(f"{sample} 끝: {num(sums[0])} 사건 -> {num(sums[1])} 후보, {size_text(os.path.getsize(final))}, {int(time.time() - started)} 초")
    DONE_NOW.add(sample)
    return True


# =====================================================================================================================
#  확인: 만든 스킴을 읽어 표로
# =====================================================================================================================
def read_check(text):
    """CheckSkim.C 의 'CHK 이름 값' 줄들을 dict 로."""
    info = dict(tree={}, cutflow=[], violation=[], range={}, nan={}, ref={}, note=[], error=[])
    for line in text.splitlines():
        if not line.startswith("CHK "):
            continue
        key, _, rest = line[4:].partition(" ")
        if key in ("tree", "ref"):
            name, n, branches = rest.split()
            info[key][name] = (int(n), int(branches))
        elif key in ("cutflow", "violation"):
            index, rest = rest.split("|", 1)                 # 칸 이름에 | 가 들어 있다 (|zVtx|)
            label, value = rest.rsplit("|", 1)
            info[key].append((int(index), label, int(float(value))))
        elif key == "range":
            name, lo, hi = rest.split()
            info["range"][name] = (float(lo), float(hi))
        elif key == "nan":
            name, n = rest.split()
            info["nan"][name] = int(n)
        elif key in ("note", "error"):
            info[key].append(rest)
        elif key in ("hibin_diff", "lumi_total", "duplicate_where"):
            info[key] = [int(float(x)) for x in rest.split()]
        else:
            info[key] = float(rest) if "." in rest else int(rest)
    return info


def ranges_text(numbers):
    """LS 번호 목록 -> '1-50, 54-67'."""
    out, numbers = [], sorted(numbers)
    start = prev = None
    for x in numbers:
        if start is None:
            start = prev = x
        elif x == prev + 1:
            prev = x
        else:
            out.append((start, prev))
            start = prev = x
    if start is not None:
        out.append((start, prev))
    return out


def lumi_tables(sample, lumi_file, check_dir, is_test):
    """(run, LS) 표: 인증 JSON -> OniaTree (스킴 전) -> 스킴.  돌려주는 값 = (글 줄 목록, 문제 목록)."""
    lines, problems = [], []
    rows = [tuple(int(x) for x in line.split()) for line in open(lumi_file)] if os.path.exists(lumi_file) else []
    if not rows:
        return lines, problems
    onia = {(r, l): n for r, l, n, _, _ in rows}
    passed = {(r, l): p for r, l, _, p, _ in rows if p > 0}
    skim = {(r, l): c for r, l, _, _, c in rows if c > 0}
    json_key = next((k for k in PATHS if k.startswith("JSON_") and sample.startswith(k[5:]) and PATHS[k]), None)
    cert = None
    if json_key:
        json_path = T.absolute(PATHS[json_key][0])
        if os.path.exists(json_path):
            cert = {(int(run), ls) for run, spans in json.load(open(json_path)).items() for a, b in spans for ls in range(a, b + 1)}
        else:
            lines.append(f"  (paths.conf 의 {json_key} 파일이 없다: {json_path})")

    def row(label, lumis, count_text):
        fraction = f"{100 * len(set(lumis) & cert) / len(cert):.2f} %" if cert else "-"
        return [label, num(len({r for r, _ in lumis})), num(len(lumis)), count_text, fraction]

    table = []
    if cert:
        table.append(["인증 JSON", num(len({r for r, _ in cert})), num(len(cert)), "-", "100 %"])
    table.append(row("OniaTree (스킴 전)", onia, f"{num(sum(onia.values()))} 사건"))
    table.append(row("  그중 사건 조건 통과", passed, f"{num(sum(passed.values()))} 사건"))
    table.append(row("스킴 (후보가 저장된 LS)", skim, f"{num(sum(skim.values()))} 후보"))
    lines.append(T.table(["단계", "run 수", "LS 수", "사건 / 후보", "JSON 대비 LS 비율"], table, right=(1, 2, 3, 4)))
    runs = sorted({r for r, _ in onia})
    if cert:
        lines.append(f"  인증 JSON: {T.absolute(PATHS[json_key][0])}")
    lines.append(f"  OniaTree 의 run 범위 {runs[0]} - {runs[-1]}")
    lost = set(passed) - set(skim)
    lines.append(f"  사건 조건을 통과했지만 저장된 후보가 없는 LS: {num(len(lost))}" + (f" (그 안의 사건 {num(sum(passed[k] for k in lost))} 개)" if lost else ""))
    processed = {}
    for r, l in sorted(onia):
        processed.setdefault(str(r), []).append(l)
    json.dump({r: [list(p) for p in ranges_text(ls)] for r, ls in processed.items()}, open(os.path.join(check_dir, f"{sample}_processed_lumis.json"), "w"))
    lines.append(f"  OniaTree 에 있는 (run, LS) 목록: {check_dir}/{sample}_processed_lumis.json   (brilcalc 에 넣을 수 있는 형식)")
    if not cert:
        lines.append("  인증 JSON 이 paths.conf 에 없어 JSON 과의 비교는 하지 않았다 (JSON_<표본 앞부분> = 경로 를 적으면 한다)")
        return lines, problems
    outside = set(onia) - cert
    lines.append(f"  JSON 밖의 LS: OniaTree {num(len(outside))}, 스킴 {num(len(set(skim) - cert))}   (0 이어야 한다)")
    if outside:
        problems.append(f"인증 JSON 밖의 LS 가 OniaTree 에 {len(outside)} 개 있다")
    missing = {}
    for r, l in sorted(cert - set(onia)):
        missing.setdefault(r, []).append(l)
    n_missing = sum(len(v) for v in missing.values())
    lines.append(f"  JSON 에는 있는데 OniaTree 에 없는 LS: {num(n_missing)} ({100 * n_missing / len(cert):.2f} %)" + (" (시험 실행이라 일부만 읽었다)" if is_test else ""))
    if missing and not is_test:
        cert_per_run = {}
        for r, _ in cert:
            cert_per_run[r] = cert_per_run.get(r, 0) + 1
        whole = [r for r in missing if len(missing[r]) == cert_per_run[r]]
        part = [r for r in missing if r not in whole]
        lines.append(f"    run 전체가 없는 것: {len(whole)} run, {num(sum(len(missing[r]) for r in whole))} LS" + (f"  ({', '.join(str(r) for r in whole[:12])}{' ...' if len(whole) > 12 else ''})" if whole else ""))
        lines.append(f"    run 은 있고 일부 LS 만 없는 것: {len(part)} run, {num(sum(len(missing[r]) for r in part))} LS")
        if part:
            detail = [[r, len(missing[r]), cert_per_run[r], ", ".join(f"{a}" if a == b else f"{a}-{b}" for a, b in ranges_text(missing[r]))[:60]] for r in part[:15]]
            lines.append(T.table(["run", "없는 LS", "인증 LS", "없는 구간"], detail, right=(1, 2)))
            if len(part) > 15:
                lines.append(f"    ... {len(part) - 15} run 더 (전체는 아래 파일)")
        json.dump({str(r): [list(p) for p in ranges_text(ls)] for r, ls in missing.items()}, open(os.path.join(check_dir, f"{sample}_missing_lumis.json"), "w"))
        lines.append(f"    없는 (run, LS) 목록: {check_dir}/{sample}_missing_lumis.json")
    return lines, problems


def check_one(sample):
    """표본 하나의 스킴을 확인한다. 돌려주는 값 = (한 줄 요약 dict, 문제 목록)."""
    prepare_code()
    is_run3, is_mc = sample.startswith("Run3"), "_MC_" in sample
    final = os.path.join(OUT, f"OniaSkim_{sample}_{OUT_NAME}.root")
    log_dir, check_dir = os.path.join(WORK, "logs", sample), os.path.join(OUT, "check")
    cuts_file = os.path.join(WORK, "conditions", f"{sample}.cuts")
    lumi_file = os.path.join(log_dir, "lumis.txt")              # skimLumi 를 (run, LS) 마다 더한 것. 표 [4] 를 만들 때만 쓴다
    plot_file = os.path.join(check_dir, f"{sample}.png")
    dup_file = os.path.join(check_dir, f"{sample}_duplicate_events.txt")
    ref = T.absolute(PATHS[f"REF_{sample}"][0]) if PATHS.get(f"REF_{sample}") else ""
    if ref and not os.path.exists(ref):
        ref = ""
    T.section(f"확인  {sample}")
    summary = json.load(open(f"{log_dir}/summary.json")) if os.path.exists(f"{log_dir}/summary.json") else {}
    config, made = "", []                                       # 스킴 파일 안의 기록 (skimConfig), 이 확인이 만든 임시 파일
    if not T.DRY:
        if not os.path.exists(final):                           # 매크로를 직접 돌려 만든 스킴 (조건을 담은 자동 이름) 이 있으면 그중 가장 새 것을 본다
            import glob
            made_by_hand = sorted(glob.glob(os.path.join(OUT, f"OniaSkim_{sample}_isMC[01]_*.root")), key=os.path.getmtime)
            if not made_by_hand:
                T.stop(f"확인할 스킴 파일이 없다: {final}\n        먼저 SKIM=True 로 스킴을 만든다")
            final = made_by_hand[-1]
            print(f"  매크로를 직접 돌려 만든 스킴을 확인한다: {os.path.basename(final)}"
                  + (f"   (같은 표본의 파일 {len(made_by_hand)} 개 중 가장 새 것)" if len(made_by_hand) > 1 else ""))
        config = stored_config(final) or ""
        if not os.path.isdir(log_dir):
            made.append(log_dir)
        if not os.path.exists(cuts_file):                       # 작업 파일이 없다 (끝나서 지워졌거나 손으로 만든 스킴): 스킴 파일 안의 기록에서 조건을 얻는다
            text = cuts_from_config(config)
            if not text:
                T.stop(f"스킴 파일 안에 조건 기록 (skimConfig) 이 없어 확인할 수 없다: {final}\n"
                       "        손으로 합친 파일이면 MergeSkim.C 의 셋째 인자에 조건 파일을 주고 다시 합친다")
            os.makedirs(os.path.dirname(cuts_file), exist_ok=True)
            open(cuts_file, "w").write(text)
            made.append(cuts_file)
        if not summary:
            summary = summary_from_config(config)
        TEMP[sample] = made
    if summary.get("test_events"):
        ref = ""                                    # 시험 실행 (일부 사건만) 은 기존 스킴과 비교하지 않는다
    command = T.root_compiled(os.path.join(MACROS, "CheckSkim.C"),
                              f'CheckSkim("{final}", "{cuts_file}", "{lumi_file}", "{ref}", {1 if CHECK_DUPLICATES else 0}, "{plot_file}", "{sample}", "{dup_file}")', BUILD)
    if T.DRY:
        print(f"[cmd] cd {MACROS} && {command}   > {log_dir}/check.log")
        return None, []
    os.makedirs(check_dir, exist_ok=True)
    for old in (lumi_file, dup_file):
        if os.path.exists(old):
            os.remove(old)
    T.compile_macros([os.path.join(MACROS, "CheckSkim.C")], BUILD, os.path.join(log_dir, "compile_check.log"))
    T.run(command, log=f"{log_dir}/check.log", cwd=MACROS)
    info = read_check(open(f"{log_dir}/check.log", errors="ignore").read())
    if "done" not in info:
        T.say(f"확인 매크로가 끝나지 않았다: {log_dir}/check.log")
        T.grep(f"{log_dir}/check.log", "rror", "CHK error")
        KEEP.add(sample)                            # 로그를 볼 수 있게 작업 파일을 남긴다
        return dict(sample=sample, verdict="확인 실패"), ["CheckSkim.C 실패"]

    out, problems = [], list(info["error"])
    ok = lambda good, text: "OK" if good else (problems.append(text) or "확인 필요")     # noqa: E731
    tree = "skimOnia" if is_run3 else "mmepevt"
    rows, branches = info["tree"].get(tree, (0, 0))
    cutflow = {index: value for index, _, value in info["cutflow"]}
    n_errors, error_lines = log_errors(log_dir)

    # ---------------------------------------------------------------- 표 1: 파일
    out.append(f"스킴 파일  {final}" + (f"   (시험 실행: 앞 {num(summary.get('events_requested', 0))} 사건만)" if summary.get("test_events") else ""))
    out.append("\n[1] 파일")
    table = [["크기", size_text(info["size_bytes"]), "", ""]]
    fresh = "chunk_candidates" in summary        # 방금 만든 스킴이면 chunk 로그의 합과 맞춰 본다. 아니면 스킴 파일 안의 기록 (skimConfig) 만 있다

    def versus(key, value, problem):
        """[비교, 판정] 두 칸: 방금 만든 스킴일 때만 chunk 로그의 합과 맞춰 본다."""
        return [f"chunk 로그의 합 {num(summary[key])}", ok(value == summary[key], problem)] if fresh else ["", ""]

    if fresh:
        table.append(["입력 OniaTree 파일 / 합친 chunk", f"{num(summary['n_inputs'])} 파일 / {num(summary['n_chunks'])} chunk", f"스킴 시간 {summary['seconds']} 초", ""])
    elif "n_inputs" in summary:
        table.append(["입력 OniaTree 파일", f"{num(summary['n_inputs'])} 파일", "", ""])
    if "events_requested" in summary:
        table.append(["전체 사건 (cutflow 첫 칸)", num(cutflow.get(0, -1)), f"돌린 OniaTree 사건 {num(summary['events_requested'])}",
                      ok(cutflow.get(0, -1) == summary["events_requested"], "cutflow 의 사건 수가 입력 OniaTree 사건 수와 다르다")])
        if summary["events_requested"] != summary["events_inputs"]:
            table.append(["  (입력 OniaTree 전체)", num(summary["events_inputs"]), "시험 실행이라 일부만 돌렸다", ""])
    if summary.get("unreadable"):
        table.append(["열 수 없는 입력 파일", f"{len(summary['unreadable'])} 개", "건너뛰었다 (아래 목록)",
                      ok(False, f"열 수 없는 입력 파일 {len(summary['unreadable'])} 개를 건너뛰었다: " + ", ".join(os.path.basename(f) for f in summary["unreadable"][:4]))])
    if summary.get("n_empty"):
        table.append(["사건이 0 개인 입력 파일", f"{summary['n_empty']} 개", "빈 OniaTree (문제 아님)", ""])
    if is_run3:
        table.append(["저장된 후보 (skimOnia 줄 수)", num(rows)] + versus("chunk_candidates", rows, "합친 파일의 후보 수가 chunk 로그의 합과 다르다"))
        if "skimOniaGen" in info["tree"]:
            gen = info["tree"]["skimOniaGen"][0]
            table.append(["gen dimuon (skimOniaGen 줄 수)", num(gen)] + versus("chunk_gen", gen, "skimOniaGen 줄 수가 chunk 로그의 합과 다르다"))
    else:
        table.append(["저장된 사건 (mmepevt 줄 수)", num(rows)] + versus("chunk_stored_events", rows, "합친 파일의 사건 수가 chunk 로그의 합과 다르다"))
        table.append(["저장된 후보 (nDimu 의 합)", num(info["candidates"])] + versus("chunk_candidates", info["candidates"], "저장된 후보 수가 chunk 로그의 합과 다르다"))
    stored = cutflow[max(cutflow)] if cutflow else -1
    table.append(["cutflow 마지막 칸 = 저장된 후보", num(stored), f"트리에서 센 후보 {num(info['candidates'])}",
                  ok(stored == info["candidates"], "cutflow 의 마지막 칸이 저장된 후보 수와 다르다")])
    if summary.get("dropped_duplicates"):
        table.append(["뺀 중복 사건 (DROP_DUPLICATES)", f"후보 {num(summary['dropped_duplicates']['candidates'])} 개", "같은 사건의 둘째부터를 뺐다", ""])
    table.append(["후보가 저장된 사건", num(info["events_with_cand"]), f"cutflow 의 값 {num(cutflow.get(5, -1))}",
                  ok(info["events_with_cand"] == cutflow.get(5, -1), "후보가 저장된 사건 수가 cutflow 와 다르다")])
    table.append(["branch 수", f"{branches} ({tree})" + (f", {info['tree']['skimOniaGen'][1]} (skimOniaGen)" if "skimOniaGen" in info["tree"] else ""), "", ""])
    table.append(["조건 기록 (skimConfig)", f"{info.get('n_skimConfig', 0)} 개", "1 개여야 한다", ok(info.get("n_skimConfig", 0) == 1, "skimConfig 가 1 개가 아니다")])
    table.append(["로그의 오류 줄", num(n_errors), "0 이어야 한다", ok(n_errors == 0, f"로그에 오류 줄이 {n_errors} 개 있다")])
    if info.get("recovered"):
        table.append(["파일 상태", "복구된 파일 (닫히지 않고 끝났다)", "", ok(False, "스킴 파일이 제대로 닫히지 않았다")])
    if info["ref"]:
        ref_rows = info["ref"].get(tree, (0, 0))[0]
        in_window = info["ref"].get("in_mass_window", (None,))[0]            # 이 스킴과 같은 질량 창 안의 기존 후보 수
        if is_run3:
            same = "같다" if ref_rows == rows else f"차이 {rows - ref_rows:+,} ({100 * (rows - ref_rows) / max(ref_rows, 1):+.3f} %)"
            table.append(["기존 스킴의 후보 수 (참고)", num(ref_rows), same, ""])
            if in_window is not None and in_window != ref_rows:
                table.append(["  그중 이 스킴의 질량 창 안", num(in_window), "같다" if in_window == rows else f"차이 {rows - in_window:+,} ({100 * (rows - in_window) / max(in_window, 1):+.3f} %)", ""])
            if "skimOniaGen" in info["ref"] and "skimOniaGen" in info["tree"]:
                g_new, g_old = info["tree"]["skimOniaGen"][0], info["ref"]["skimOniaGen"][0]
                table.append(["기존 스킴의 gen dimuon (참고)", num(g_old), "같다" if g_new == g_old else f"차이 {g_new - g_old:+,}", ""])
        else:
            ref_cands = info["ref"].get("candidates", (0, 0))[0]
            table.append(["기존 스킴의 사건 수 (참고)", num(ref_rows), "같다" if ref_rows == rows else f"차이 {rows - ref_rows:+,}", ""])
            table.append(["기존 스킴의 후보 수 (참고)", num(ref_cands), "같다" if ref_cands == info["candidates"] else f"차이 {info['candidates'] - ref_cands:+,}", ""])
            if in_window is not None and in_window != ref_cands:
                table.append(["  그중 이 스킴의 질량 창 안", num(in_window), "같다" if in_window == info["candidates"] else f"차이 {info['candidates'] - in_window:+,}", ""])
    out.append(T.table(["항목", "값", "비교", "판정"], table, right=(1,)))
    if info["ref"]:
        out.append(f"  기존 스킴: {ref}\n  (조건이나 입력을 바꿨으면 다른 것이 정상이다)")
    for line in error_lines:
        out.append(f"  오류 줄: {line}")
    for path in summary.get("unreadable", []):
        out.append(f"  열 수 없는 입력: {path}")

    # ---------------------------------------------------------------- 표 2: cutflow
    out.append("\n[2] cutflow (앞 조건을 모두 통과한 수)")
    korean = {0: "읽은 사건", 1: "사건: run 범위", 2: "사건: HLT bit", 3: "사건: |zVtx|", 4: "사건: hiBin", 5: "사건: 후보가 저장된 사건",
              6: "후보: 전체", 7: "후보: gen 짝", 8: "후보: 질량 창", 9: "후보: 부호", 10: "후보: pT, |y|", 11: "후보: VtxProb",
              12: "후보: trigger 짝", 13: "후보: 뮤온 종류", 14: "후보: 뮤온 품질", 15: "후보: 뮤온 acceptance", 16: "후보: 추가 조건",
              17: "후보: 저장 (중복 사건을 뺀 뒤)"}
    table, previous = [], None
    for index, _, value in info["cutflow"]:
        base = cutflow[0] if index == 5 else previous
        ratio = "" if index in (0, 6) or not base else f"{100 * value / base:.2f} %"
        table.append([korean.get(index, str(index)), num(value), ratio + (" (읽은 사건 대비)" if index == 5 and ratio else "")])
        if index != 5:
            previous = value
    out.append(T.table(["단계", "남은 수", "앞 단계 대비"], table, right=(1, 2)))

    # ---------------------------------------------------------------- 표 3: 저장된 값
    out.append("\n[3] 저장된 값에 조건을 다시 걸어 본 결과 (어긴 수는 0 이어야 한다)")
    cuts = dict(line.split("=", 1) for line in open(cuts_file).read().splitlines() if "=" in line and not line.startswith("#"))
    cuts = {k.strip(): v.strip() for k, v in cuts.items()}
    violation = {index: value for index, _, value in info["violation"]}
    rng = info["range"]

    def span(name, digits=3):
        return f"{rng[name][0]:.{digits}f} ~ {rng[name][1]:.{digits}f}" if name in rng else "-"

    acc = {"step": f"|eta| < {cuts['MU_ETA_SPLIT']}: pT > {cuts['MU_PT_MID']}, 그 밖: pT > {cuts['MU_PT_FWD']}", "lowpt": "pp 저 pT 지도",
           "run2": "2018 J/psi acceptance", "none": "없음"}[cuts["MU_ACC"]] + (f", |eta| < {cuts['MU_ETA_MAX']}" if cuts["MU_ETA_MAX"] != "none" else "")
    not_stored = "" if is_run3 else " (mmepevt 에 값이 없어 다시 보지 못한다)"
    table = [
        ["run 범위", cuts["RUN_RANGE"], "-" if is_mc else span("run", 0), num(violation.get(1, 0))],
        ["HLT bit (사건)", cuts["EVT_TRIG_BITS"] + not_stored, "", num(violation.get(2, 0))],
        ["|zVtx|", "< " + cuts["ZVTX_MAX"] if cuts["ZVTX_MAX"] != "none" else "none", "최대 " + (f"{rng['absZ'][1]:.3f}" if "absZ" in rng else "-"), num(violation.get(3, 0))],
        ["hiBin", cuts["HIBIN"], span("hiBin", 0), num(violation.get(4, 0))],
        ["gen 짝 (MC)", cuts["GEN_MATCH"], "", num(violation.get(7, 0))],
        ["질량", cuts["MASS"], span("mass"), num(violation.get(8, 0))],
        ["부호", cuts["SIGN"], f"OS {num(info['n_os'])}, SS {num(info['n_ss'])}", num(violation.get(9, 0))],
        ["dimuon pT, |y|", f"pT {cuts['QQ_PT']}, |y| < {cuts['QQ_ABSY_MAX']}", f"pT {span('pt')}, |y| 최대 " + (f"{rng['absY'][1]:.3f}" if "absY" in rng else "-"), num(violation.get(10, 0))],
        ["VtxProb", "> " + cuts["VTXPROB_MIN"] + not_stored, "최소 " + (f"{rng['vtxProb'][0]:.4f}" if "vtxProb" in rng else "-"), num(violation.get(11, 0))],
        ["trigger 짝", f"dimuon {cuts['QQ_TRIG_BITS']}, 뮤온 {cuts['MU_TRIG_BITS']}" + not_stored, "", num(violation.get(12, 0))],
        ["뮤온 종류", f"mask {cuts['MUON_MASK']}" + not_stored, "", num(violation.get(13, 0))],
        ["뮤온 품질", f"nTrk > {cuts['MU_NTRK_MIN']}, nPix > {cuts['MU_NPIX_MIN']}, |dxy| < {cuts['MU_DXY_MAX']}, |dz| < {cuts['MU_DZ_MAX']}" + not_stored, "", num(violation.get(14, 0))],
        ["뮤온 acceptance", acc, f"pT 최소: |eta| < {info.get('mu_eta_split', 1.6):g} 에서 " + (f"{rng['muPtMid'][0]:.3f}" if "muPtMid" in rng else "-")
         + ", 그 밖 " + (f"{rng['muPtFwd'][0]:.3f}" if "muPtFwd" in rng else "-") + ", |eta| 최대 " + (f"{rng['muAbsEta'][1]:.3f}" if "muAbsEta" in rng else "-"), num(violation.get(15, 0))],
        ["추가 조건", cuts["EXTRA_CUT"], "", num(violation.get(16, 0))],
    ]
    out.append(T.table(["조건", "설정", "저장된 값의 범위", "어긴 수"], table, right=(3,)))
    n_violations = sum(violation.values())
    ok(n_violations == 0, f"조건을 어긴 후보·사건이 {n_violations} 개 있다")
    if isinstance(block_of(sample)[1]["RUN_RANGE"], dict):
        out.append("  run 범위는 입력 파일마다 달라서 (RUN_RANGE 가 dict) 여기서는 다시 걸지 않았다. 대신 아래 중복 사건 수를 본다")
    for note in info["note"]:
        out.append(f"  참고: {note}")
    extra = [["질량이 NaN / inf", num(info["nan"].get("mass", 0)), ok(info["nan"].get("mass", 0) == 0, "질량이 NaN 인 후보가 있다")],
             ["ctau 가 NaN / inf", num(info["nan"].get("ctau", 0)), "참고 (뒤 단계가 걸러낸다)" if info["nan"].get("ctau", 0) else "OK"],
             ["ctauErr 가 NaN / inf", num(info["nan"].get("ctauErr", 0)), "참고 (뒤 단계가 걸러낸다)" if info["nan"].get("ctauErr", 0) else "OK"]]
    if "duplicate_events" in info:
        n_dup = info["duplicate_events"]
        share = f" (후보가 저장된 사건의 {100 * n_dup / max(info['events_with_cand'], 1):.2f} %)" if n_dup else ""
        extra.append(["중복 사건 (같은 run, LS, event 가 두 번)", num(n_dup) + share,
                      ok(n_dup == 0, f"같은 사건이 두 번 저장된 것이 {n_dup:,} 개 있다 (입력 OniaTree 에 같은 사건이 두 번 들어 있다). "
                                     "DROP_DUPLICATES=True 로 다시 만들면 둘째부터를 뺀다")])
    elif is_mc:
        extra.append(["중복 사건", "-", "MC 는 보지 않는다 (run, LS 가 없다)"])
    else:
        extra.append(["중복 사건", "-", "건너뜀 (CHECK_DUPLICATES = False)"])
    if "hibin_diff" in info and info["hibin_diff"][0] > 0:
        total, same, near = info["hibin_diff"]
        allowed = 0.001 * total + 3 * (0.001 * total) ** 0.5       # 차이가 1 보다 큰 사건: 0.1 % 까지 + 통계 요동 3 sigma (사건이 적은 시험 실행 때문)
        extra.append(["centrality: 표로 계산한 값 = OniaTree 의 Centrality", f"{100 * same / total:.3f} %  (차이 1 이내 {100 * near / total:.3f} %)",
                      ok(total - near <= allowed, "표로 계산한 hiBin 이 OniaTree 의 Centrality 와 많이 다르다")])
    out.append(T.table(["그 밖의 확인", "값", "판정"], extra, right=(1,)))
    if info.get("duplicate_events") and "duplicate_where" in info:
        out.append(f"  중복 사건이 있는 곳: run {info['duplicate_where'][0]} 개, LS {num(info['duplicate_where'][1])} 개.  목록 (run LS 사건 수): {dup_file}")

    # ---------------------------------------------------------------- 표 4: (run, LS)
    if not is_mc:
        out.append("\n[4] (run, LS): 인증 JSON -> OniaTree (스킴 전) -> 스킴")
        lumi_lines, lumi_problems = lumi_tables(sample, lumi_file, check_dir, bool(summary.get("test_events")))
        out += lumi_lines
        problems += lumi_problems

    if os.path.exists(plot_file):
        out.append(f"\n[그림] {plot_file}\n  질량 (전체 / pT >= 6.5 GeV), dimuon pT, y, {'hiBin' if 'PbPb' in sample else 'zVtx'}, 뮤온 pT 대 |eta|")
    verdict = "문제 없음" if not problems else f"확인 필요 {len(problems)} 건"
    out.append(f"\n[결과] {sample}: {verdict}")
    for problem in problems:
        out.append(f"  - {problem}")
    text = "\n".join(out)
    print(text, flush=True)
    record = ""                                 # 확인 표 파일의 끝에 스킴 파일 안의 기록 (만든 때, 입력, 조건) 을 붙인다
    if config.strip():
        lines = config.rstrip("\n").split("\n")
        inputs = [i for i, line in enumerate(lines) if re.match(r"^#\s+\d+\s+/", line)]
        if len(inputs) > 12:                    # 입력 파일이 많으면 앞의 10 개만 적는다 (전체는 스킴 파일 안에 있다)
            lines[inputs[10]:inputs[-1] + 1] = [f"#   ... 입력 파일 {len(inputs) - 10} 개 더 (전체는 스킴 파일 안에: root -l -b -q 'ShowConfig.C(\"스킴 파일\")')"]
        record = "\n[기록] 이 스킴을 만든 조건과 입력 (스킴 파일 안의 skimConfig)\n" + "\n".join(lines) + "\n"
    open(os.path.join(check_dir, f"{sample}.txt"), "w").write(f"# {time.strftime('%Y-%m-%d %H:%M')}  {' '.join(sys.argv)}\n{text}\n{record}")
    if os.path.exists(lumi_file):
        os.remove(lumi_file)
    if n_errors:
        KEEP.add(sample)                        # 로그에 오류 줄이 있으면 볼 수 있게 작업 파일을 남긴다
    return dict(sample=sample, size=size_text(info["size_bytes"]), events=cutflow.get(0, 0), candidates=info["candidates"], verdict=verdict), problems
