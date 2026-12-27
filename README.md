# skimed_final — OniaTree 에서 스킴 파일 만들기

OniaTree (`hionia/myTree`) 를 읽어 J/ψ, ψ(2S) 분석용 스킴 파일을 만드는 코드입니다.
Run3 (pp 2024, PbPb 2023) 와 Run2 (pp 2017, PbPb 2018) 를 같은 코드로 돌립니다.

이 글은 요약입니다. 자세한 내용은 [skimed_final_guide.md](skimed_final_guide.md) (설명서) 에 있습니다.

## 저장소에 없는 것

- 입력 OniaTree. 서버의 `/data/Oniatree/` 아래에 있고, 경로 목록은 `config/paths.conf` 입니다.
- 결과 폴더 `output/`. 스킴 파일이 커서 올리지 않습니다.
- ROOT 와 python3 가 있어야 합니다 (다른 python 패키지는 쓰지 않습니다). ROOT 6.34 와 6.42, python 3.8 ~ 3.14 에서 돌려 보았습니다.
  ROOT 가 켜져 있으면 그것을 쓰고, 아니면 `config/root_env.sh` 가 찾아서 켭니다.

## 방법 1. `run_skim.py` 로 돌리기 (보통 이쪽)

```bash
cd skimed_final                                                                    # 서버: /data/users/hanseul/charmonium_2611/skimed_final
python3 run_skim.py --dry-run                                                      # 무엇을 할지만 본다 (실행하지 않음)
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=test1 TEST_EVENTS=300000   # 앞 30 만 사건만 (약 1 분)
python3 run_skim.py                                                                # run_skim.py 맨 위의 값 그대로
```

결과는 `output/<OUT_NAME>/` 에 생깁니다.

| 파일 | 내용 |
|---|---|
| `OniaSkim_<표본>_<OUT_NAME>.root` | 스킴 파일 |
| `check/<표본>.txt`, `check/<표본>.png` | 확인 표와 확인 그림 |

끝나면 이 둘만 남습니다. 도는 동안에는 `work/` 폴더 (로그, 조건 파일, 컴파일 결과) 가 생겼다가 끝나면 지워집니다. 실패한 표본의 것은 남습니다.
어떤 조건으로 만든 스킴인지는 스킴 파일 안에 적혀 있고 (`macros/ShowConfig.C` 로 본다), 확인 표 파일의 끝에도 붙어 있습니다.

고칠 값은 모두 `run_skim.py` 맨 위 "수정하는 곳" 에 있습니다. 명령줄에 `이름=값` 으로 적어도 같습니다.

| 번호 | 이름 | 뜻 |
|---|---|---|
| [1] | `SAMPLES` | 스킴할 표본. `*` 를 쓸 수 있다. `all` 은 전부 |
| [2] | `OUT_NAME` | 저장 이름 |
| [3] | `JOBS`, `TEST_EVENTS`, `KEEP_WORK` 등 | 동시에 돌릴 수, 시험용 사건 수, 작업 파일을 남길지 |
| [4] | `SKIM`, `CHECK`, `DROP_DUPLICATES` 등 | 할 일 켜고 끄기 |
| [5] | `RUN3_PB`, `RUN3_PP`, `RUN2_PB`, `RUN2_PP` | 스킴 조건 (질량 창, 부호, 뮤온 조건 등). 표본 종류마다 한 묶음 |

```bash
python3 run_skim.py SAMPLES='Run3_PbPb2023_*' OUT_NAME=v1                                       # 데이터와 MC 를 한 번에
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=jpsi RUN3_PB.MASS_DATA='[2.6, 3.5]'     # 조건 한 칸 바꾸기
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=v1 SKIM=False                           # 확인 표만 다시 본다
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=v1 CHECK=False                          # 확인 없이 스킴만
```

확인 표 맨 끝의 `[결과]` 줄이 `문제 없음` 이면 모든 확인을 통과한 것입니다.

## 방법 2. 매크로를 직접 돌리기

`run_skim.py` 없이 매크로만 돌려도 같은 스킴이 나옵니다. 조건 파일을 따로 만들거나 넘길 필요가 없습니다.
표본, 출력 폴더, 사건 범위, 스킴 조건은 `macros/SkimRun3.C` (Run2 는 `SkimRun2.C`) 맨 위 "수정하는 곳" 에 적혀 있습니다.

```bash
cd skimed_final
eval "$(bash config/root_env.sh)"        # ROOT 켜기 (이미 켜져 있으면 그대로 둔다)
cd macros                                # 매크로는 macros 폴더에서 돌린다

# 1) 스킴.  필요한 것만 인자로 준다: 표본 이름, 출력 파일 (비우면 자동 이름), 첫 사건, 끝 사건
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "", 0, 30000)'           # 앞 3 만 사건만 (빠른 시험)

# 2) 확인.  * 를 쓰면 맞는 것 중 가장 새 파일을 본다.  "CHK violation" 줄이 모두 0 이고 "CHK done 1" 이 나오면 된다
root -l -b -q 'CheckSkim.C("../output/manual/OniaSkim_Run3_PbPb2023_Data_*.root")'

# 2') 확인을 표로 보려면 (SKIM=False 를 붙인다)
cd .. && python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_DIR=output OUT_NAME=manual SKIM=False
```

- 인자 없이 `root -l -b -q 'SkimRun3.C'` 로 돌리면 맨 위의 값 그대로 돕니다 (표본 전체).
- 표본의 입력 파일이 여럿이어도 (`config/paths.conf` 의 그 이름) 모두 순서대로 이어 읽어 스킴 파일 하나를 만듭니다. 따로 합치지 않습니다.
- 출력은 맨 위의 `OUT_DIR` (기본 `output/manual`) 에, 조건을 담은 이름으로 생깁니다. 낱말의 뜻은 설명서 9 절에 있습니다.

  `OniaSkim_Run3_PbPb2023_Data_isMC0_m2p5_4p4_pt0_50_y0_2p4_cent0_180_trkMu_muPt3p5_1p5_OS_slim_Effw0_Accw0_evt0_30000_261225.root`

- 이름을 직접 정하려면 맨 위의 `OUTPUT_FILE` 줄의 주석을 풀거나, 둘째 인자에 적습니다.
- 매크로 이름 뒤에 `+` 를 붙이면 (`SkimRun3.C+(...)`) 컴파일해서 돕니다. 결과와 속도는 같고, `macros/` 에 `SkimRun3_C.so` 같은 파일이 남습니다.
- `run_skim.py` 로 돌릴 때는 `run_skim.py` 의 조건이, 매크로를 직접 돌릴 때는 매크로 맨 위의 조건이 쓰입니다. 지금 두 곳의 값은 같습니다.
- 한 줄로 도는 것이라 큰 표본은 오래 걸립니다 (PbPb 2023 데이터 전체 약 40 분). 큰 표본은 `run_skim.py` 가 나눠서 동시에 돌립니다.

| 매크로 | 하는 일 |
|---|---|
| `SkimRun3.C` (Run3), `SkimRun2.C` (Run2) | OniaTree → 스킴. 맨 위에 표본, 출력, 사건 범위, 조건 |
| `CheckSkim.C` | 확인용 숫자와 그림 |
| `ShowConfig.C` | 스킴 파일에 적힌 조건과 입력 보기 |
| `MergeSkim.C`, `DropDuplicates.C`, `CountEntries.C` | 나눠 돌린 조각 합치기, 중복 사건 지우기, 사건 수 세기 (필요할 때만) |

MC, Run2, 나눠 돌려 합치기의 예는 설명서 9 절에 있습니다.

## 표본 이름

| 종류 | `SAMPLES` 에 적는 이름 | 출력 트리 |
|---|---|---|
| Run3 PbPb 2023 | `Run3_PbPb2023_Data`, `Run3_PbPb2023_MC_Jpsi_Prompt`, `Run3_PbPb2023_MC_Jpsi_NonPrompt` | `skimOnia` (MC 는 `skimOniaGen` 도) |
| Run3 pp 2024 | `Run3_pp2024_Data`, `Run3_pp2024_MC_Jpsi_Prompt`, `Run3_pp2024_MC_Jpsi_NonPrompt`, `Run3_pp2024_MC_Psi2S_Prompt` | `skimOnia` (MC 는 `skimOniaGen` 도) |
| Run2 PbPb 2018 | `Run2_PbPb2018_Data`, `Run2_PbPb2018_MC_Jpsi_Prompt`, `..._Jpsi_NonPrompt`, `..._Psi2S_Prompt`, `..._Psi2S_NonPrompt` | `mmepevt` |
| Run2 pp 2017 | `Run2_pp2017_Data`, `Run2_pp2017_MC_Jpsi_Prompt`, `..._Jpsi_NonPrompt`, `..._Psi2S_Prompt`, `..._Psi2S_NonPrompt` | `mmepevt` |

새 OniaTree 는 `config/paths.conf` 에 같은 규칙의 이름으로 한 줄을 더 적으면 됩니다.

## 폴더

| 파일 | 하는 일 |
|---|---|
| `run_skim.py` | 실행 파일. **고치는 곳은 여기** |
| `config/paths.conf` | 입력 OniaTree 목록 |
| `config/skimtools.py`, `config/runtools.py`, `config/root_env.sh` | `run_skim.py` 가 부르는 것. 고칠 일 없음 |
| `macros/SkimRun3.C`, `macros/SkimRun2.C` | 스킴 매크로 (Run3, Run2). 직접 돌릴 때는 맨 위의 값을 고친다 |
| `macros/MergeSkim.C`, `macros/DropDuplicates.C`, `macros/CheckSkim.C`, `macros/CountEntries.C`, `macros/ShowConfig.C` | 합치기, 중복 제거, 확인, 사건 수 세기, 스킴에 적힌 조건 보기 |
| `macros/include/` | 조건의 뜻, 입력 목록 읽기, OniaTree 읽기, centrality 표 |
| `skimed_final_guide.md` | 설명서 |

## 설명서에 있는 것

| 절 | 내용 |
|---|---|
| 3, 4 | 고치는 곳과 조건 하나하나의 뜻, 기본값 |
| 5, 6 | 입력 표본의 사건 수, 출력 파일의 트리와 branch |
| 7 | 확인 표 읽는 법 |
| 8 | 자주 쓰는 실행 예 |
| 9 | 매크로를 직접 돌리기 (전체) |
| 10 | 검증 결과와 검증하다 찾은 입력 파일의 문제 |
| 11 | trigger bit 번호 |
| 12 | 다른 서버나 내 컴퓨터로 옮기기 |
