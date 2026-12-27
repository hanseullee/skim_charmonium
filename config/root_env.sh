# =====================================================================================================================
# root_env.sh — 이 컴퓨터에서 ROOT 를 찾아 켭니다 (run_skim.py 가 부른다).  고칠 필요가 없습니다.
#   실행 파일이 부릅니다. 손으로 확인하려면:  bash config/root_env.sh   (켜는 명령만 보여 주고 아무것도 바꾸지 않음)
#
#   찾는 순서
#     1) 이미 켜져 있음   : root 가 PATH 에 있고 6.30 이상이면 그대로 씁니다 (6.34 와 6.42 에서 돌려 보았습니다)
#     2) conda 환경       : conda 가 깔린 곳(CONDA_EXE, ~/miniforge3, ~/miniconda3, ~/anaconda3, /opt/conda ...)의
#                           모든 환경 중 root-config 와 python3 가 있고 ROOT 6.34 인 첫 환경을 conda activate 합니다
#     3) thisroot.sh      : $ROOTSYS, /opt/root*, /usr/local/root*, ~/root*, Homebrew 의 thisroot.sh 를 source 합니다
#     6.34 가 없으면 6.30 이상 중 가장 새 판을 쓰고 경고합니다. 아무것도 없으면 무엇을 깔면 되는지 알려 주고 실패합니다.
#
#   직접 고르고 싶을 때 (셸에서 export)
#     SKIM_CONDA_ENV=root634          conda 환경 이름이나 경로를 지정
#     SKIM_ROOT_VERSION=6.34          찾을 ROOT 판 (앞부분 일치)
#     이 스크립트 대신 config/paths.conf 의 ROOT_SETUP 에 켜는 명령을 직접 적어도 됩니다 (예: source /opt/root/bin/thisroot.sh)
# =====================================================================================================================

if [ "${SKIM_ROOT_FIND:-0}" = 1 ] || { [ -n "${BASH_VERSION:-}" ] && [ "${BASH_SOURCE[0]}" = "$0" ]; }; then
  # ---- 찾기 (bash 로 실행): 켜는 명령 한 줄을 stdout 에 씁니다. 안내 글은 stderr.
  want=${SKIM_ROOT_VERSION:-6.34}
  vkey() { echo "$1" | awk -F'[./]' '{printf "%03d%03d%03d\n", $1, $2, $3}'; }   # 6.34.10 -> 006034010 (판 비교용)
  found=""; found_v=""; best=""; best_v=""; best_k=""
  consider() {   # consider <켜는 명령> <root-config 경로> <설명>
    local v; v=$("$2" --version 2>/dev/null) || return 0
    if [ -n "${SKIM_CONDA_ENV:-}" ]; then   # 환경을 지정했으면 그 conda 환경만 봄
      [ "$4" = conda ] || return 0
      case "$3" in "$SKIM_CONDA_ENV"|*/"$SKIM_CONDA_ENV") ;; *) return 0;; esac
    fi
    case "$v" in "$want"*) [ -z "$found" ] && { found=$1; found_v=$v; found_d=$3; };; esac
    local k; k=$(vkey "$v")
    [ "$k" \> "$(vkey 6.29.99)" ] && [ "$k" \> "${best_k:-0}" ] && { best=$1; best_v=$v; best_k=$k; best_d=$3; }
    return 0
  }

  # 1) 이미 켜져 있음: PATH 의 root 가 6.30 이상이면 그대로 씁니다 (SKIM_CONDA_ENV, SKIM_ROOT_VERSION 을 정했으면 아래에서 찾습니다)
  if [ -z "${SKIM_CONDA_ENV:-}${SKIM_ROOT_VERSION:-}" ] && command -v root >/dev/null 2>&1 && command -v root-config >/dev/null 2>&1; then
    v=$(root-config --version 2>/dev/null)
    if [ "$(vkey "$v")" \> "$(vkey 6.29.99)" ]; then
      echo "[root_env] 이미 켜져 있는 ROOT $v 를 씁니다 ($(command -v root))" >&2; echo ":"; exit 0
    fi
  fi

  # 2) conda: 깔린 곳(base)마다 base 자신, base/envs/*, conda env list 에 있는 다른 경로의 환경
  bases=""
  [ -n "${CONDA_EXE:-}" ] && bases="$(cd "$(dirname "$CONDA_EXE")/.." 2>/dev/null && pwd -P)"
  for b in "$HOME/miniforge3" "$HOME/mambaforge" "$HOME/miniconda3" "$HOME/anaconda3" "$HOME/conda" \
           /opt/conda /opt/miniforge3 /opt/miniconda3 /opt/anaconda3 /usr/local/miniforge3 /usr/local/conda; do
    [ -d "$b" ] && bases="$bases
$(cd "$b" && pwd -P)"
  done
  seen=" "
  while IFS= read -r base; do
    [ -n "$base" ] && [ -f "$base/etc/profile.d/conda.sh" ] || continue
    case "$seen" in *" $base "*) continue;; esac; seen="$seen$base "
    envs="$base"
    [ -d "$base/envs" ] && envs="$envs
$(ls -d "$base"/envs/*/ 2>/dev/null | sed 's|/$||')"
    [ -x "$base/bin/conda" ] && envs="$envs
$("$base/bin/conda" env list 2>/dev/null | awk '!/^#/ && NF {print $NF}' | grep '^/')"
    while IFS= read -r e; do
      [ -n "$e" ] && [ -x "$e/bin/root-config" ] && [ -x "$e/bin/python3" ] || continue
      case "$seen" in *" $e "*) continue;; esac; seen="$seen$e "
      consider "source '$base/etc/profile.d/conda.sh' && conda activate '$e'" "$e/bin/root-config" "$e" conda
    done <<< "$envs"
  done <<< "$bases"

  # 3) thisroot.sh
  for t in "${ROOTSYS:+$ROOTSYS/bin/thisroot.sh}" /opt/root*/bin/thisroot.sh /usr/local/root*/bin/thisroot.sh \
           "$HOME"/root*/bin/thisroot.sh /opt/homebrew/bin/thisroot.sh /usr/local/bin/thisroot.sh; do
    [ -n "$t" ] && [ -f "$t" ] && [ -x "$(dirname "$t")/root-config" ] || continue
    [ -d "$(dirname "$t")/../conda-meta" ] && continue          # conda 로 깐 ROOT 의 thisroot.sh 는 쓰면 안 됨 (2) 에서 다룸)
    consider "source '$t'" "$(dirname "$t")/root-config" "$t" thisroot
  done

  if [ -n "$found" ]; then
    echo "[root_env] ROOT $found_v : $found_d" >&2; echo "$found"
  elif [ -n "$best" ]; then
    echo "[root_env] 경고: ROOT $want 이 없어 ROOT $best_v 를 씁니다 ($best_d). 검증은 6.34 로 했습니다" >&2; echo "$best"
  else
    echo "[root_env] ERROR: ROOT ${want} (6.30 이상) 를 찾지 못했습니다${SKIM_CONDA_ENV:+ (SKIM_CONDA_ENV=$SKIM_CONDA_ENV)}." >&2
    echo "           설치: mamba create -n skim -c conda-forge root=6.34   (그 뒤 conda activate skim)" >&2
    echo "           다른 곳에 있다면 config/paths.conf 의 ROOT_SETUP 에 켜는 명령을 직접 적습니다." >&2
    exit 1
  fi
  exit 0
fi

# ---- 켜기 (source 로 불림, bash·zsh 모두 됨)
if command -v root-config >/dev/null 2>&1 && python3 -c "import ROOT" >/dev/null 2>&1 \
   && case "$(root-config --version 2>/dev/null)" in "${SKIM_ROOT_VERSION:-6.34}"*) true;; *) false;; esac; then
  echo "[root_env] 이미 켜진 ROOT $(root-config --version) 를 씁니다 ($(command -v root))" >&2
else
  _skim_root_cmd=$(SKIM_ROOT_FIND=1 bash "$SKIM_HOME/config/root_env.sh") && eval "$_skim_root_cmd"
  unset _skim_root_cmd
fi
command -v root-config >/dev/null 2>&1
