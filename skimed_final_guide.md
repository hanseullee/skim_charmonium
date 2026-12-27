# skimed_final 설명서 — OniaTree 에서 스킴 파일 만들기

짧은 요약은 [README.md](README.md) 에 있습니다. 이 글은 필요할 때 찾아보는 자세한 설명서입니다.

| 절 | 내용 |
|---|---|
| 1 | 빠른 시작 |
| 2 | 폴더 |
| 3 | `run_skim.py` 에서 고치는 곳 |
| 4 | 조건 |
| 5 | 입력 표본 |
| 6 | 출력 파일 |
| 7 | 확인 표 |
| 8 | 자주 쓰는 예 |
| 9 | 매크로를 직접 돌리기 |
| 10 | 검증 (2026-12-24) |
| 11 | trigger bit |
| 12 | 다른 서버나 내 컴퓨터로 옮길 때 |

OniaTree (`hionia/myTree`) 를 읽어 분석용 스킴 파일을 만드는 코드만 모은 폴더입니다.
Run3 (pp 2024, PbPb 2023, 5.36 TeV) 와 Run2 (pp 2017, PbPb 2018, 5.02 TeV) 를 같은 실행 파일 하나로 돌립니다.

- 실행 파일은 `run_skim.py` 하나입니다. 고칠 값은 모두 이 파일 맨 위 `수정하는 곳` 에 있습니다.
- 입력 OniaTree 목록은 `config/paths.conf` 에 있습니다.
- 스킴이 끝나면 확인 표가 화면에 찍히고 파일로도 남습니다.

## 1. 빠른 시작

```bash
cd /data/users/hanseul/charmonium_2611/skimed_final
python3 run_skim.py --dry-run                                                      # 무엇을 할지만 본다 (실행하지 않음)
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=test1 TEST_EVENTS=300000   # 앞 30 만 사건만 (약 1 분)
python3 run_skim.py                                                                # run_skim.py 맨 위의 값 그대로
```

- ROOT 는 켜 두지 않아도 됩니다. `config/root_env.sh` 가 찾아 켭니다 (6.34 먼저). 이미 켜져 있으면 (6.30 이상) 그것을 씁니다.
- 결과는 `output/<OUT_NAME>/` 에 생깁니다 (`OUT_DIR` 을 바꿨으면 `<OUT_DIR>/<OUT_NAME>/`). 끝나면 스킴 파일과 `check/` 만 남습니다.
- `Ctrl-C` 로 멈춘 뒤 같은 명령을 다시 치면 끝난 chunk 는 건너뛰고 이어서 합니다. 이미 끝난 표본도 건너뜁니다.
- 같은 `OUT_NAME` 에 조건을 바꿔 다시 돌리면 멈춥니다 (앞 결과를 덮어쓰지 않게). `OUT_NAME` 을 바꾸거나 `OVERWRITE=True` 를 줍니다.

## 2. 폴더

| 파일 | 하는 일 | 고칠 일 |
|---|---|---|
| `run_skim.py` | 실행 파일. 표본·저장 이름·스킴 조건·실행 방법을 정한다 | **여기를 고친다** |
| `config/paths.conf` | 입력 OniaTree 목록 (표본 이름 = 경로), 인증 JSON, 기존 스킴 경로 | 입력이 바뀔 때 |
| `config/skimtools.py` | `run_skim.py` 아래쪽이 부르는 것: 조건 파일 쓰기, chunk 나누기, 실행, 합치기, 확인 표 | 없음 |
| `config/runtools.py` | 명령 실행, 동시 실행, 표 찍기 | 없음 |
| `config/root_env.sh` | ROOT 찾기 | 없음 |
| `macros/SkimRun3.C` | Run3 OniaTree → `skimOnia` (후보 하나가 한 줄) | 직접 돌릴 때만 맨 위의 값 (9 절) |
| `macros/SkimRun2.C` | Run2 OniaTree → `mmepevt` (사건 하나가 한 줄) | 직접 돌릴 때만 맨 위의 값 (9 절) |
| `macros/MergeSkim.C` | chunk 파일 합치기 | 없음 |
| `macros/DropDuplicates.C` | 두 번 들어 있는 사건의 둘째부터를 지운다 (`DROP_DUPLICATES = True` 일 때만) | 없음 |
| `macros/CheckSkim.C` | 만든 스킴을 읽어 확인용 숫자를 찍는다 | 없음 |
| `macros/CountEntries.C` | 입력 파일의 사건 수 세기 | 없음 |
| `macros/ShowConfig.C` | 스킴 파일 안에 적힌 기록 (만든 때, 입력, 조건) 을 찍는다 | 없음 |
| `macros/include/skim_cuts.hxx` | 조건의 뜻 (어떤 값이 어떤 비교가 되는지), cutflow | 새 조건을 만들 때 |
| `macros/include/onia_run3.hxx` | Run3 OniaTree 읽기, `skimOnia` 의 branch | 없음 |
| `macros/include/onia_run2.hxx` | Run2 OniaTree 읽기 | 없음 |
| `macros/include/centrality.hxx` | PbPb centrality 표 (2023, 2018) 와 Ncoll | 없음 |
| `macros/include/skim_job.hxx` | 매크로를 직접 돌릴 때: `paths.conf` 에서 입력 찾기, 매크로 안의 조건 묶음 풀기 | 없음 |
| `README.md`, `skimed_final_guide.md` | 요약, 설명서 (이 글) | 없음 |
| `.gitignore` | git 에 올리지 않을 것의 목록 (`output/`, 컴파일 산출물) | 없음 |

결과 폴더 `output/<OUT_NAME>/`:

| 파일 | 내용 |
|---|---|
| `OniaSkim_<표본>_<OUT_NAME>.root` | 스킴 파일 |
| `check/<표본>.txt` | 확인 표 (화면에 찍힌 것과 같다) |
| `check/<표본>.png` | 확인 그림: 질량 (전체, pT ≥ 6.5 GeV), dimuon pT, y, hiBin 또는 zVtx, 뮤온 pT 대 \|η\| |
| `check/<표본>_processed_lumis.json` | OniaTree 에 있는 (run, LS) 목록 (데이터) |
| `check/<표본>_missing_lumis.json` | 인증 JSON 에는 있는데 OniaTree 에 없는 (run, LS) (JSON 이 있을 때) |
| `check/<표본>_duplicate_events.txt` | 두 번 들어 있는 사건이 있는 (run, LS) 목록 (있을 때만) |

끝나면 위의 것만 남습니다. 도는 동안에는 `work/` 폴더에 작업 파일이 생기고, 그 표본이 끝나면 지워집니다.

| `work/` 안의 것 | 쓰임 |
|---|---|
| `build/<시각>_<번호>/` | 매크로를 컴파일한 결과 (`.so` 등). 코드는 `macros/` 의 것을 그대로 쓰고 복사하지 않는다 |
| `chunks/<표본>/` | 입력을 잘라 만든 조각 스킴 (합친 뒤 지운다), 이어하기에 쓰는 기록 `plan.txt` |
| `conditions/<표본>.cuts` | 매크로가 읽는 조건 파일 |
| `logs/<표본>/` | chunk 마다의 로그, `merge.log`, `check.log` |
| `settings_skim.txt` | 그 실행에 쓴 `run_skim.py` 의 값 |

- 실패한 표본의 작업 파일은 남습니다. 로그를 보고 고친 뒤 같은 명령으로 다시 실행하면 이어서 하고, 끝나면 지워집니다.
- 작업 파일을 일부러 남기려면 `KEEP_WORK=True` 를 줍니다.
- 도는 동안에는 `macros/SkimRun*.C` 와 `macros/include/` 를 고치지 않습니다. 고치면 합치기 전에 알아채고 멈춥니다 (`OVERWRITE=True` 로 다시 돌린다).
- 어떤 조건과 입력으로 만든 스킴인지는 스킴 파일 안의 `skimConfig` 에 적혀 있습니다. `root -l -b -q 'macros/ShowConfig.C("스킴.root")'` 로 보고, 확인 표 파일 (`check/<표본>.txt`) 의 끝에도 붙어 있습니다.
- `<OUT_DIR>/entries_cache.txt` 는 입력 파일의 사건 수를 적어 둔 것입니다 (다음 실행에서 다시 세지 않게). 지워도 됩니다.

## 3. `run_skim.py` 에서 고치는 곳

| 번호 | 이름 | 뜻 |
|---|---|---|
| [1] | `SAMPLES` | 스킴할 표본. `paths.conf` 의 이름. `*` 를 쓸 수 있다 (`"Run3_PbPb2023_*"`, `"all"`) |
| [2] | `OUT_NAME`, `OUT_DIR`, `OVERWRITE` | 저장 이름과 위치. 같은 이름의 스킴이 있으면 멈춘다 (`OVERWRITE = True` 면 다시 만든다) |
| [3] | `JOBS`, `CHUNK_EVENTS`, `TEST_EVENTS`, `KEEP_CHUNKS`, `KEEP_WORK` | 동시에 돌릴 수, chunk 크기, 시험용 사건 수, chunk 파일과 작업 폴더를 남길지 |
| [4] | `SKIM`, `CHECK`, `CHECK_DUPLICATES`, `DROP_DUPLICATES`, `DRY_RUN` | 할 일 켜고 끄기 |
| [5] | `RUN3_PB`, `RUN3_PP`, `RUN2_PB`, `RUN2_PP` | 스킴 조건. 표본 종류마다 한 묶음 |

값을 바꾸는 방법은 두 가지이고 결과는 같습니다.

- 파일을 고친다: `run_skim.py` 맨 위의 값을 바꾸고 `python3 run_skim.py`
- 명령줄에 적는다: `python3 run_skim.py 이름=값 ...`
  - 조건 한 칸: `RUN3_PB.MASS_DATA='[2.6, 3.5]'`
  - 모든 묶음의 같은 칸: `MUON_MASK=10`

표본 이름의 앞부분으로 조건 묶음이 정해집니다.

| 표본 이름이 시작하는 말 | 조건 묶음 | 매크로 | 출력 트리 |
|---|---|---|---|
| `Run3_PbPb` | `RUN3_PB` | `SkimRun3.C` | `skimOnia` |
| `Run3_pp` | `RUN3_PP` | `SkimRun3.C` | `skimOnia` |
| `Run2_PbPb` | `RUN2_PB` | `SkimRun2.C` | `mmepevt` |
| `Run2_pp` | `RUN2_PP` | `SkimRun2.C` | `mmepevt` |

이름에 `_MC_` 가 있으면 MC 로 봅니다 (`MASS_MC`, `GEN_MATCH`, `WRITE_GEN` 을 쓴다). 그 밖은 데이터입니다.

## 4. 조건

`None` 은 그 조건을 쓰지 않는다는 뜻입니다. 기본값은 기존 스킴을 만든 값과 같습니다.

| 조건 | 뜻 | Run3 PbPb | Run3 pp | Run2 PbPb | Run2 pp |
|---|---|---|---|---|---|
| `MASS_DATA` | 데이터 질량 창, 하한 ≤ m < 상한 [GeV] | 2.5–4.4 | 2.5–4.4 | None | None |
| `MASS_MC` | MC 질량 창 | None | None | None | None |
| `SIGN` | `"OS"`, `"SS"`, `"ALL"` | OS | OS | ALL | ALL |
| `QQ_PT` | dimuon pT, 하한 ≤ pT < 상한 [GeV] | 0–50 | 0–50 | None | None |
| `QQ_ABSY_MAX` | \|y\| < 값 | 2.4 | 2.4 | None | None |
| `VTXPROB_MIN` | vertex 확률 > 값 | 0.01 | 0.01 | 0.01 | 0.01 |
| `MUON_MASK` | 뮤온 종류. 8 tracker, 2 global, 10 둘 다 | 8 | 8 | 10 | 10 |
| `MU_NTRK_MIN`, `MU_NPIX_MIN` | nTrkWMea > 값, nPixWMea > 값 | 5, 0 | 5, 0 | 5, 0 | 5, 0 |
| `MU_DXY_MAX`, `MU_DZ_MAX` | \|dxy\| < 값, \|dz\| < 값 [cm] | 0.3, 20 | 0.3, 20 | 0.3, 20 | 0.3, 20 |
| `MU_ACC` | acceptance 모양 | step | lowpt | none | none |
| `MU_ETA_MAX` | \|η\| < 값 | 2.4 | 2.4 | None | None |
| `MU_ETA_SPLIT`, `MU_PT_MID`, `MU_PT_FWD` | step: \|η\| < 1.6 이면 pT > 3.5, 그 밖 pT > 1.5 | 1.6, 3.5, 1.5 | (step 일 때만) | (step 일 때만) | (step 일 때만) |
| `ZVTX_MAX` | \|zVtx\| < 값 [cm] | 15 | None | None | None |
| `HIBIN` | 하한 ≤ hiBin < 상한 | 0–180 | — | None | — |
| `RUN_RANGE` | run 범위 (데이터) | None | None | DoubleMuon PD 는 327122 까지 | None |
| `EVT_TRIG_BITS` | 사건 HLT bit | None | None | 12 | 3 |
| `QQ_TRIG_BITS` | dimuon trigger 짝 bit | None | 1 | 12 | 3 |
| `MU_TRIG_BITS` | 두 뮤온 trigger 짝 bit | None | 1 | None | None |
| `GEN_MATCH` | MC: gen 과 짝지어진 후보만 | True | False | True | True |
| `WRITE_GEN` | MC: `skimOniaGen` 도 쓴다 | True | True | — | — |
| `BRANCHES_DATA` | 데이터의 branch 묶음 | slim | full | — | — |
| `POLARIZATION`, `EP_INDEX` | 각도 branch 추가 | False | False | — | — |
| `EXTRA_CUT` | 추가 조건 식 | None | None | None | None |

질량 창은 OniaTree 에 들어 있는 범위 안에서만 듣습니다. 입력에 없는 질량은 창을 넓혀도 나오지 않습니다.

| 표본 | OniaTree 에 들어 있는 질량 | 기본 창 2.5–4.4 로 저장되는 범위 |
|---|---|---|
| Run3 PbPb 2023 데이터 | 2.4–4.2 GeV | 2.5–4.2 GeV |
| Run3 pp 2024 데이터 | 2.3–4.0 GeV 와 6 GeV 이상 | 2.5–4.0 GeV |

PbPb 는 OniaTree 생산 설정에 `dimuonSelection = "mass >= 2.4 && mass <= 4.2 && pt >= 3"` 가 있습니다 (`/data/Oniatree/PbPb2023/production_configs/hioniaanalyzer_PbPbPrompt_13_2_X_DATA_cfg.py`). 4.2 GeV 위가 필요하면 스킴이 아니라 OniaTree 를 다시 만들어야 합니다. 실제로 저장된 범위는 확인 표 [3] 의 "저장된 값의 범위" 칸에 나옵니다. MC OniaTree 에는 이런 질량 제한이 없습니다.

`MU_ACC` 의 모양:

- `"step"`: \|η\| < `MU_ETA_SPLIT` 이면 pT > `MU_PT_MID`, 그 밖이면 pT > `MU_PT_FWD`
- `"lowpt"`: 기존 pp 2024 스킴의 저 pT 지도. \|η\| < 1.0: pT ≥ 3.3, 1.0–1.3: 3.3 → 2.1 (직선), 1.3–1.7: 1.53 → 1.0 (직선), 1.7–2.4: pT ≥ 1.0
- `"run2"`: 2018 J/ψ trigger acceptance. \|η\| < 1.2: pT ≥ 3.5, 1.2–2.1: pT ≥ 5.47 − 1.89\|η\|, 2.1–2.4: pT ≥ 1.5
- `"none"`: pT 조건 없음 (`MU_ETA_MAX` 만)

`EXTRA_CUT` 은 표에 없는 조건을 식으로 적는 칸입니다.

- 쓸 수 있는 이름: `mass pt y pt1 eta1 pt2 eta2 vtxProb ctau ctauErr ctau3D ctauErr3D zVtx hiBin` (`pt1`, `eta1` = μ⁺, `pt2`, `eta2` = μ⁻)
- 예: `"pt >= 3 && pt1 > 2 && pt2 > 2"`, `"abs(y) > 1.6"`, `"ctauErr > 0 && ctauErr < 0.3"`
- 식이 틀리면 스킴을 시작하기 전에 멈추고, 쓸 수 있는 이름을 알려 줍니다.

새 조건을 코드에 넣고 싶으면 `macros/include/skim_cuts.hxx` 의 세 곳을 고칩니다:
`Cuts` 의 멤버, `Cuts::set` 의 한 줄 (조건 파일의 이름), `firstFailedCand` 의 한 줄 (비교).
그다음 `config/skimtools.py` 의 `COMMON_KEYS` 와 `cuts_text` 에 이름을 더하고, `run_skim.py` 의 묶음에 값을 적습니다.
매크로를 직접 돌릴 때도 쓰려면 `macros/include/skim_job.hxx` 의 `Conditions` 와 `resolveConditions`, 매크로 맨 위의 조건 묶음에도 같은 이름을 더합니다.

## 5. 입력 표본 (`config/paths.conf`)

| 표본 이름 | 입력 | 사건 수 |
|---|---|---|
| `Run3_PbPb2023_Data` | HIPhysicsRawPrime0–31, PromptReco v2 + v1 (64 파일) | 313,547,357 |
| `Run3_PbPb2023_MC_Jpsi_Prompt`, `..._NonPrompt` | J/ψ MC (HYDJET embedded) | 19,449,877 / 17,619,697 |
| `Run3_pp2024_Data` | ppRef 2024 (1,532 파일. 그중 101 개는 빈 파일, 2 개는 잘린 파일) | 1,517,529,627 |
| `Run3_pp2024_MC_Jpsi_Prompt`, `..._NonPrompt`, `Run3_pp2024_MC_Psi2S_Prompt` | Pythia MC | 9,539,719 / 9,293,734 / 10,504,778 |
| `Run2_PbPb2018_Data` | DoubleMuon PD + DoubleMuonPsiPeri PD | 56,079,816 + 32,817,755 |
| `Run2_PbPb2018_MC_Jpsi_Prompt`, `..._NonPrompt`, `Run2_PbPb2018_MC_Psi2S_Prompt`, `..._NonPrompt` | 2018 MC | 29,109,992 / 19,909,560 / 3,372,107 / 3,615,686 |
| `Run2_pp2017_Data` | DoubleMuon PD | 857,917,330 |
| `Run2_pp2017_MC_Jpsi_Prompt`, `..._NonPrompt`, `Run2_pp2017_MC_Psi2S_Prompt`, `..._NonPrompt` | 2017 MC | 39,385,104 / 38,310,876 / 9,909,857 / 935,769 |

- GEN-only 파일 (pp 2015, pp 2024 NoFilter) 은 reco 후보가 없어 스킴 대상이 아닙니다. `paths.conf` 에 `GENONLY_...` 로 경로만 적어 두었습니다.
- 새 OniaTree 를 넣으려면 `paths.conf` 에 같은 규칙의 이름으로 한 줄을 더 적습니다.
  코드는 이름의 앞부분 (`Run3_PbPb`, `Run3_pp`, `Run2_PbPb`, `Run2_pp`) 과 `_MC_` 만 봅니다. `Jpsi`, `Psi2S` 같은 입자 이름은 표시일 뿐이라, 다른 J/ψ·ψ(2S) OniaTree 도 같은 식으로 넣습니다.
  예: `Run3_PbPb2023_Data_PD12 = /data/.../HIRun2023A_PromptReco_v2_HIPhysicsRawPrime12.root` (파일 하나만 돌릴 때)

## 6. 출력 파일

Run3 (`SkimRun3.C`):

| 이름 | 내용 |
|---|---|
| `skimOnia` | dimuon 후보 하나가 한 줄. 데이터 slim 은 34 branch (PbPb), MC 와 full 은 전체 branch |
| `skimOniaGen` | MC: gen dimuon 하나가 한 줄 (사건 조건만 통과하면 모두). 효율·acceptance 의 분모 |
| `skimLumi` | 데이터: (run, LS) 마다 읽은 사건 수, 사건 조건을 통과한 수, 저장한 후보 수 |
| `hCutflow` | 조건을 하나씩 통과한 수 (18 칸. 마지막 칸 = 저장된 후보) |
| `hHiBin`, `hHiBinDiff` | PbPb: 표로 계산한 hiBin, (표 hiBin) − (OniaTree 의 Centrality) |
| `skimConfig` | 만든 때, 입력 파일 목록, 조건 (글). `ShowConfig.C` 로 본다 |

- branch 이름과 형은 기존 스킴 (`/data/Oniatree/charmonium_files/skim/OniaSkim_Run3_*`) 과 같습니다. `jpsi_final/1_mother` 가 그대로 읽습니다.
- PbPb 의 `hiBin` 은 `SumET_HF` 를 2023 centrality 표에 넣어 다시 계산한 값입니다. 데이터에는 `hiBinUp`, `hiBinDown` (표의 계통 변화) 도 있습니다.
- PbPb MC 의 `weight` = Ncoll(hiBin) × `Gen_weight` 입니다. 데이터의 `weight` 는 1 입니다.
- 효율·acceptance·T&P 보정은 스킴에 넣지 않습니다 (뒤 단계에서 적용).

Run2 (`SkimRun2.C`):

| 이름 | 내용 |
|---|---|
| `mmepevt` | 사건 하나가 한 줄, dimuon 은 배열 `[nDimu]`. 저장할 dimuon 이 있는 사건만 |
| `skimLumi`, `hCutflow`, `hHiBin`, `hHiBinDiff`, `skimConfig` | Run3 와 같다 |

- `mmepevt` 의 branch: `event runN lumi vz nDimu mass y pt pt1 pt2 eta eta1 eta2 recoQQsign ctau3D ctau3DErr ctau3DRes ctau3D2S ctau3DErr2S ctau3DRes2S weight TnPweight`. PbPb 에는 `cBin cBinUp cBinDown` 이 더 있습니다.
- 기존 Run2 분석 코드 (`psi2S_merged_5/0_datasets`) 가 그대로 읽는 이름입니다.
- `recoQQsign` 은 다른 배열과 같은 자리 `[nDimu]` 에 씁니다 (옛 매크로는 입력 후보 번호 자리에 써서 부호가 밀려 있었다. 10 절).
- `cBin` 은 데이터에서는 HF 표 (Nominal) 로 계산한 값이고 `cBinUp`, `cBinDown` 이 같이 저장됩니다. PbPb MC 에서는 OniaTree 의 `Centrality` 그대로입니다.
- `weight` 는 데이터 1, pp MC 는 `Gen_weight`, PbPb MC 는 Ncoll(Centrality) × `Gen_weight` 입니다. `TnPweight` 는 항상 1 입니다 (T&P 보정은 뒤 단계에서 한다).

## 7. 확인 표

`CHECK = True` 이면 스킴 뒤에 표 네 개가 찍히고 그림 한 장이 생깁니다. 표는 `output/<OUT_NAME>/check/<표본>.txt`, 그림은 `<표본>.png` 에 저장됩니다.
스킴을 다시 만들지 않고 표만 다시 보려면 `python3 run_skim.py OUT_NAME=<이름> SKIM=False` 입니다.

| 표 | 보는 것 | 문제 없을 때 |
|---|---|---|
| [1] 파일 | 크기, 합친 chunk 수, cutflow 의 사건 수 = 입력 OniaTree 사건 수, 저장된 후보 = chunk 로그의 합, branch 수, 로그의 오류 줄, 기존 스킴의 후보 수 | 판정이 모두 OK |
| [2] cutflow | 조건마다 남은 수와 앞 단계 대비 비율 | — |
| [3] 저장된 값 | 저장된 값에 조건을 다시 걸어 어긴 수, 저장된 값의 범위, NaN 수, 중복 사건 수, centrality 표와 OniaTree 값이 같은 비율 | 어긴 수 0, 중복 0 |
| [4] (run, LS) | 인증 JSON → OniaTree (스킴 전) → 스킴 의 run 수, LS 수, JSON 대비 비율. 없는 run·LS 목록 | JSON 밖의 LS 0 |

- 맨 끝의 `[결과]` 줄이 `문제 없음` 이면 모든 판정이 통과한 것입니다. 아니면 무엇이 걸렸는지 그 아래에 적힙니다.
- 확인 표 파일의 끝에는 `[기록]` 으로 그 스킴을 만든 조건과 입력이 붙어 있습니다 (스킴 파일 안의 `skimConfig`).
- `SKIM=False` 로 나중에 다시 볼 때는 조건을 스킴 파일 안의 기록에서 읽습니다. chunk 로그는 지워졌으므로 "chunk 로그의 합" 과 비교하는 칸은 비어 있습니다.
- `기존 스킴의 후보 수` 는 참고용입니다. 조건이나 입력을 바꾸면 다른 것이 정상입니다.
- `중복 사건` 이 0 이 아니면 입력 OniaTree 에 같은 사건이 두 번 들어 있는 것입니다. 어느 (run, LS) 인지는 `check/<표본>_duplicate_events.txt` 에 적힙니다. `DROP_DUPLICATES=True` 로 다시 만들면 둘째부터를 뺍니다.
- 입력 파일을 열 수 없으면 (잘린 파일) 그 파일을 건너뛰고 표에 `확인 필요` 로 적습니다.
- 인증 JSON 은 2023 PbPb 것만 서버에 있습니다. 다른 표본은 `paths.conf` 의 `JSON_...` 에 경로를 적으면 비교합니다.
- Run2 의 `mmepevt` 에는 뮤온 품질·trigger 값이 저장되지 않아, [3] 에서 그 조건은 다시 걸어 보지 못합니다 (표에 그렇게 적힙니다).

## 8. 자주 쓰는 예

```bash
# Run3 PbPb: 데이터와 MC 를 한 번에
python3 run_skim.py SAMPLES='Run3_PbPb2023_*' OUT_NAME=v1

# J/psi 질량 창만, 전방 뮤온 pT > 2 GeV
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=jpsi_mu2 RUN3_PB.MASS_DATA='[2.6, 3.5]' RUN3_PB.MU_PT_FWD=2.0

# global 뮤온만 (tracker + global)
python3 run_skim.py SAMPLES='Run3_*' OUT_NAME=glb MUON_MASK=10

# 0-100 % (hiBin 0-200)
python3 run_skim.py SAMPLES='Run3_PbPb2023_*' OUT_NAME=cent0_100 RUN3_PB.HIBIN='[0, 200]'

# 같은 부호도 저장
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=allsign RUN3_PB.SIGN=ALL

# polarization branch 추가
python3 run_skim.py SAMPLES='Run3_PbPb2023_*' OUT_NAME=pol RUN3_PB.POLARIZATION=True

# 두 번 들어 있는 사건 빼기 (데이터)
python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=nodup DROP_DUPLICATES=True

# Run2 전체
python3 run_skim.py SAMPLES='Run2_*' OUT_NAME=run2_v1 JOBS=32
```

오래 걸리는 실행은 tmux 안에서 돌립니다.

```bash
tmux new -s skim
```

```bash
cd /data/users/hanseul/charmonium_2611/skimed_final && python3 run_skim.py SAMPLES=all OUT_NAME=v1 JOBS=32 2>&1 | tee output/v1.log
```

`run_skim.py` 없이 매크로를 직접 돌리는 방법은 9 절에 있습니다.

## 9. 매크로를 직접 돌리기

`run_skim.py` 없이 매크로만 돌려도 같은 스킴이 나옵니다. 파일 하나만 빨리 돌려 볼 때, 어느 단계에서 문제가 생기는지 볼 때 씁니다.
조건 파일을 따로 만들거나 넘기지 않습니다. 값은 모두 매크로 맨 위 "수정하는 곳" 에 있습니다.

| 순서 | 매크로 | 하는 일 | 필요한가 |
|---|---|---|---|
| 0 | — | ROOT 켜기 | 필요 |
| 1 | `SkimRun3.C` (Run3), `SkimRun2.C` (Run2) | 맨 위의 값을 고치고 돌린다. OniaTree → 스킴 파일 | 필요 |
| 2 | `CheckSkim.C` | 확인용 숫자와 그림 | 선택 |
| 3 | `MergeSkim.C`, `DropDuplicates.C`, `CountEntries.C` | 나눠 돌린 조각 합치기, 중복 사건 지우기, 사건 수 세기 | 필요할 때만 |

`run_skim.py` 로 돌릴 때와 다른 점:

- 조건은 `run_skim.py` 가 아니라 매크로 맨 위의 조건 묶음에서 옵니다. 이름과 뜻은 `run_skim.py` 와 같고, 지금 두 곳의 값은 같습니다. 한쪽을 고쳐도 다른 쪽은 바뀌지 않습니다.
- 입력을 나눠 동시에 돌려 주지 않습니다. 한 줄이 표본 전체를 순서대로 돕니다 (PbPb 2023 데이터 전체 약 40 분, `run_skim.py` 는 약 25 분).
- 이어하기와 덮어쓰기 보호가 없습니다. 같은 출력 이름이면 그냥 덮어씁니다.
- `work/` 같은 작업 폴더가 생기지 않습니다. 생기는 것은 스킴 파일뿐입니다 (`+` 를 붙여 컴파일하면 `macros/` 에 `SkimRun3_C.so` 같은 파일도 남습니다).
- 확인 결과가 표가 아니라 `CHK ...` 줄로 나옵니다 (표로 보는 방법은 2 단계에 있습니다).

### 0) 준비

```bash
cd /data/users/hanseul/charmonium_2611/skimed_final
eval "$(bash config/root_env.sh)"        # ROOT 켜기 (이 서버에서는 conda activate root634 와 같다. 이미 켜져 있으면 그대로 둔다)
cd macros                                # 아래 명령은 모두 macros 폴더에서 친다
```

### 1) 스킴 만들기

`SkimRun3.C` 맨 위 "수정하는 곳" 의 네 가지를 봅니다 (Run2 는 `SkimRun2.C`, 같은 꼴입니다).

| 번호 | 이름 | 뜻 |
|---|---|---|
| [1] | `SAMPLE` | `config/paths.conf` 에 적힌 표본 이름. 그 표본의 파일을 모두 적힌 순서대로 이어 읽는다. 이름으로 PbPb / pp, 데이터 / MC 도 정해진다 |
| [1] | `INPUT_FILES` | 주석으로 적혀 있다. 주석을 풀면 `paths.conf` 대신 그 경로의 파일을 읽는다 (여러 개면 쉼표, `*` 가능). 그때도 `SAMPLE` 은 종류를 정하는 데 쓰인다 |
| [2] | `OUT_DIR` | 출력 폴더 (기본 `../output/manual`). 파일 이름은 조건에서 자동으로 짓는다 (아래 표). 폴더는 알아서 만든다 |
| [2] | `OUTPUT_FILE` | 주석으로 적혀 있다. 주석을 풀면 자동 이름 대신 그 파일에 쓴다 |
| [3] | `FIRST_EVENT`, `LAST_EVENT` | 사건 범위 [처음, 끝). 이어 읽은 입력 전체에서 센 번호. `LAST_EVENT = -1` 이면 끝까지 |
| [4] | `Skim::Conditions::PbPb()`, `pp()` 의 두 묶음 | 스킴 조건. `run_skim.py` 의 묶음과 이름·뜻이 같다 (4 절). `SAMPLE` 이 PbPb 면 앞의 것, pp 면 뒤의 것을 쓴다 |

조건 묶음 안에서는 한 줄에 `이름 = 값;` 입니다.

| 값 | 적는 법 | `run_skim.py` 에서는 |
|---|---|---|
| 쓰지 않는 조건 | `MASS_MC = NONE;` | `None` |
| 수 | `QQ_ABSY_MAX = 2.4;` | `2.4` |
| 범위, 목록 | `MASS_DATA = {2.6, 3.5};`, `EVT_TRIG_BITS = {24, 25, 26};` | `[2.6, 3.5]` |
| 켬 / 끔 | `GEN_MATCH = true;` | `True` |
| 글 | `SIGN = "OS";`, `EXTRA_CUT = "pt >= 3 && pt1 > 2";` | `"OS"` |

고친 뒤 돌립니다.

```bash
root -l -b -q 'SkimRun3.C'
```

파일을 고치지 않고 필요한 것만 인자로 줄 수도 있습니다. 앞에서부터 표본 이름 (또는 파일 경로), 출력 파일, 첫 사건, 끝 사건입니다. 비운 것은 맨 위의 값을 씁니다.

```bash
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "", 0, 30000)'                 # 앞 3 만 사건만 (빠른 시험)
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_MC_Jpsi_Prompt", "", 0, 30000)'       # MC. gen dimuon 트리 skimOniaGen 도 같이 나온다
root -l -b -q 'SkimRun2.C("Run2_pp2017_MC_Jpsi_Prompt", "", 0, 30000)'         # Run2 는 SkimRun2.C
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "../output/manual/my_skim.root", 0, 30000)'     # 출력 이름을 직접 줄 때
```

화면에는 이렇게 나옵니다.

```
[SkimRun3] 입력 64 파일 (../config/paths.conf 의 Run3_PbPb2023_Data) 의 사건 수를 센다
[SkimRun3] 표본 Run3_PbPb2023_Data: 읽을 파일 64 개, 313547357 사건
[SkimRun3] 출력 ../output/manual/OniaSkim_Run3_PbPb2023_Data_isMC0_m2p5_4p4_pt0_50_y0_2p4_cent0_180_trkMu_muPt3p5_1p5_OS_slim_Effw0_Accw0_evt0_30000_261225.root
[SkimRun3] 조건 (macros/SkimRun3.C 맨 위의 PbPb 조건)
IS_MC          = 0
...
[SkimRun3] done: 30000 events -> 12881 candidates in ../output/manual/OniaSkim_Run3_PbPb2023_Data_isMC0_..._evt0_30000_261225.root  (2 s)
```

- 매크로 이름 뒤에 `+` 를 붙이면 (`SkimRun3.C+(...)`) 컴파일해서 돕니다. 결과와 속도는 같습니다 (300 만 사건에서 19 초와 18 초). 처음 한 번 20 초쯤 더 걸리고 `macros/` 에 `SkimRun3_C.so` 같은 파일이 남습니다.
- 시작할 때 입력 파일을 하나씩 열어 사건 수를 셉니다. 열 수 없는 파일 (잘린 파일) 과 빈 파일은 알려 주고 건너뜁니다. pp 2024 데이터는 파일이 1,532 개라 여기서 시간이 걸립니다.
- 표본의 입력 파일이 여럿이면 모두 이어 읽어 스킴 파일 하나를 만듭니다. 2018 PbPb 데이터처럼 파일마다 run 범위가 다른 경우 (`RUN_RANGE = "HIDoubleMuonPD_: 0 327122";` = 파일 이름에 그 글자가 있으면 그 범위) 도 한 번에 됩니다.
- 모르는 표본 이름이면 `paths.conf` 에 있는 이름을 알려 주고 멈춥니다. 조건 이름을 잘못 적으면 컴파일할 때 그 줄을 알려 줍니다.
- 어떤 조건과 입력으로 만들었는지는 스킴 파일 안에 적힙니다: `root -l -b -q 'ShowConfig.C("../output/manual/OniaSkim_Run3_PbPb2023_Data_*.root")'` (`*` 를 쓰면 맞는 것 중 가장 새 파일)

출력 파일 이름은 조건에서 자동으로 지어집니다. 기존 스킴·RooDataSet 파일과 같은 규칙입니다 (소수점은 `p`, 범위는 `_`, 끝에 날짜). 쓰지 않는 조건의 낱말은 빠집니다.

```
OniaSkim_Run3_PbPb2023_Data_isMC0_m2p5_4p4_pt0_50_y0_2p4_cent0_180_trkMu_muPt3p5_1p5_OS_slim_Effw0_Accw0_All_261225.root
```

| 낱말 | 뜻 | 조건 |
|---|---|---|
| `Run3_PbPb2023_Data` | 표본 이름 | `SAMPLE` |
| `isMC0`, `isMC1` | 데이터, MC | 표본 이름 |
| `m2p5_4p4` | 질량 창 2.5–4.4 GeV | `MASS_DATA`, `MASS_MC` |
| `pt0_50` | dimuon pT 0–50 GeV | `QQ_PT` |
| `y0_2p4` | \|y\| < 2.4 | `QQ_ABSY_MAX` |
| `cent0_180` | hiBin 0–180 (PbPb) | `HIBIN` |
| `trkMu`, `glbMu`, `glbOnlyMu` | 뮤온 종류 8, 10, 2 | `MUON_MASK` |
| `muPt3p5_1p5`, `lowPtAcc`, `run2Acc` | 뮤온 acceptance: step 의 pT 하한 (mid, fwd), pp 저 pT 지도, 2018 J/ψ | `MU_ACC`, `MU_PT_MID`, `MU_PT_FWD` |
| `OS`, `SS`, `allSign` | dimuon 부호 | `SIGN` |
| `evtTrig12`, `qqTrig12`, `muTrig1` | 요구한 trigger bit | `EVT_TRIG_BITS`, `QQ_TRIG_BITS`, `MU_TRIG_BITS` |
| `genMatch` | MC: gen 짝을 요구했다 | `GEN_MATCH` |
| `slim` | 데이터: slim branch | `BRANCHES_DATA` |
| `pol`, `run374668_375823`, `extraCut` | polarization branch, run 범위, 추가 조건이 있을 때 | `POLARIZATION`, `RUN_RANGE`, `EXTRA_CUT` |
| `Effw0_Accw0` | 효율·acceptance 가중치를 넣지 않았다 (이 코드는 항상 0) | — |
| `All`, `evt0_30000`, `files1` | 표본 전체, 사건 범위 [처음, 끝), 경로로 직접 준 파일 수 | `FIRST_EVENT`, `LAST_EVENT`, `INPUT_FILES` |
| `261225` | 만든 날 (연월일) | — |

`run_skim.py` 로 만든 스킴의 이름은 전과 같이 `OniaSkim_<표본>_<OUT_NAME>.root` 입니다.

### 2) 확인

```bash
root -l -b -q 'CheckSkim.C("../output/manual/OniaSkim_Run3_PbPb2023_Data_*.root")'
```

`*` 를 쓰면 맞는 것 중 가장 새 파일을 봅니다 (파일 이름을 다 적어도 됩니다). 조건은 스킴 파일 안의 기록에서 읽습니다. `CHK <이름> <값>` 줄이 찍힙니다.

| 줄의 예 | 뜻 |
|---|---|
| `CHK tree skimOnia 12881 34` | 트리의 줄 수와 branch 수 |
| `CHK cutflow 8\|cand: mass\|37240` | 그 조건까지 통과한 수 |
| `CHK violation 8\|cand: mass\|0` | 저장된 값에 조건을 다시 걸어 어긴 수. 모두 0 이어야 한다 |
| `CHK range mass 2.50001 4.19988` | 저장된 값의 최소와 최대 |
| `CHK nan mass 0` | NaN / inf 인 수. 0 이어야 한다 |
| `CHK duplicate_events 0` | 두 번 들어 있는 사건 수 (데이터) |
| `CHK done 1` | 끝까지 돌았다. 이 줄이 없으면 중간에 멈춘 것이다 |

그림과 (run, LS) 목록도 받으려면 인자를 더 줍니다. 차례로 스킴, 조건 파일 (비우면 스킴 안의 기록), (run, LS) 목록을 쓸 파일, 비교할 기존 스킴, 중복 찾기 (1 / 0), 그림 파일, 그림 제목입니다.

```bash
root -l -b -q 'CheckSkim.C("../output/manual/OniaSkim_Run3_PbPb2023_Data_*.root", "", "../output/manual/lumis.txt", "", 1, "../output/manual/check.png", "manual test")'
```

7 절의 표로 보려면 `run_skim.py` 의 확인만 부릅니다. `output/<이름>/` 폴더에서 그 표본의 스킴 (매크로가 지은 이름) 중 가장 새 것을 찾아 확인합니다.

```bash
cd .. && python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_DIR=output OUT_NAME=manual SKIM=False
```

- `SKIM=False` 를 붙입니다. 빼면 그 이름으로 스킴을 새로 만들려다가, 이미 파일이 있다고 알리고 멈춥니다 (손으로 만든 파일은 지워지지 않습니다).
- 일부 사건만 돌린 파일이면 표 [4] 에 "OniaTree 에 없는 LS" 가 많이 나옵니다. 정상입니다.

### 3) 나눠서 돌리고 합치기 (필요할 때만)

사건 범위를 나눠 동시에 돌리면 빨라집니다. 조각마다 출력 이름을 다르게 주고, 끝나면 합칩니다.

```bash
mkdir -p ../output/manual
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "../output/manual/part0.root", 0, 15000)' > ../output/manual/part0.log 2>&1 &
root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "../output/manual/part1.root", 15000, 30000)' > ../output/manual/part1.log 2>&1 &
wait                                     # 둘 다 끝날 때까지 기다린다
grep "done:" ../output/manual/part*.log
ls ../output/manual/part*.root > ../output/manual/parts.txt        # 조각 목록 (한 줄에 파일 하나, 사건 순서대로)
root -l -b -q 'MergeSkim.C("../output/manual/parts.txt", "../output/manual/OniaSkim_Run3_PbPb2023_Data_merged.root")'
```

`+` 를 붙여 컴파일해서 돌릴 때는 먼저 `root -l -b -q -e '.L SkimRun3.C+'` 로 한 번 컴파일해 둡니다. 컴파일이 안 된 채로 동시에 띄우면 같은 `.so` 를 동시에 만들다가 깨집니다.

```
../output/manual/part0.log:[SkimRun3] done: 15000 events -> 6362 candidates in ../output/manual/part0.root  (2 s)
../output/manual/part1.log:[SkimRun3] done: 15000 events -> 6519 candidates in ../output/manual/part1.root  (2 s)
MERGED skimOnia 12881
MERGED skimLumi 160
```

- 합친 파일에는 첫 조각에 적힌 조건이 옮겨 적힙니다. 합친 뒤 조각 (`part*.root`) 과 목록은 지워도 됩니다.
- 두 번 들어 있는 사건을 빼려면 합치기 전에 `root -l -b -q 'DropDuplicates.C("../output/manual/parts.txt")'` 를 돌립니다. 같은 (run, LS, event) 가 두 번 있으면 목록에서 나중에 나온 것을 조각 파일에서 지웁니다 (되돌릴 수 없습니다). `DROPPED` 줄이 지운 사건 수, 후보 수, 다시 쓴 조각 수입니다.
- 입력 파일의 사건 수만 보려면 목록 파일 (한 줄에 경로 하나) 을 만들어 `root -l -b -q 'CountEntries.C("목록.txt")'` 를 돌립니다. `-1` 이 나오면 열 수 없는 파일입니다.

## 10. 검증 (2026-12-24)

기본 조건 그대로 모든 표본을 돌려 기존 스킴 (`/data/Oniatree/charmonium_files/skim/`) 과 비교했습니다.
결과는 `output/valid/` 에 있고, 표본마다의 확인 표와 그림은 `output/valid/check/` 에 있습니다.
"내용 같음" 은 줄 순서와 무관한 checksum 으로 모든 공통 branch 의 값을 비교한 것입니다.

| 표본 | 읽은 사건 | 새 스킴 | 기존 스킴 | 비교 |
|---|---|---|---|---|
| Run3 PbPb 2023 데이터 | 313,547,357 | 138,215,615 후보 | 138,215,615 | 34 branch 내용 같음 |
| Run3 PbPb MC prompt | 19,449,877 | 4,618,002 후보, gen 19,127,744 | 4,618,002, gen 19,127,744 | 내용 같음 (아래 고친 branch 3 개 제외) |
| Run3 PbPb MC nonprompt | 17,619,697 | 2,985,556 후보, gen 16,050,643 | 2,985,556, gen 16,050,643 | 내용 같음 (〃) |
| Run3 pp 2024 데이터 | 1,517,529,627 | 22,105,418 후보 | 39,198,150 줄 (질량 창 없음, 2.3–150 GeV) | 같은 질량 창 (2.5–4.0 GeV) 의 22,105,418 개가 내용까지 같음 (branch 85 개) |
| Run3 pp MC prompt | 9,539,719 | 1,560,679 후보 | 3,081,818 줄 | 기존 파일에 문제 (아래 3) |
| Run3 pp MC nonprompt | 9,293,734 | 1,414,146 후보 | 2,463,391 줄 | 〃 |
| Run3 pp MC ψ(2S) prompt | 10,504,778 | 1,764,126 후보 | 없음 | — |
| Run2 PbPb 2018 데이터 | 88,897,571 | 4,408,790 사건, 4,602,655 후보 | 4,408,790, 4,602,655 | 사건 순서·운동량·cBin 같음. `recoQQsign` 만 다름 (아래 1) |
| Run2 pp 2017 데이터 | 857,917,330 | 47,994,571 사건, 48,398,942 후보 | 47,994,571, 48,398,942 | 사건 순서·운동량 같음. `recoQQsign` 만 다름 (아래 1) |
| Run2 PbPb MC (J/ψ PR, NP, ψ(2S) PR, NP) | 29.1 M, 19.9 M, 3.4 M, 3.6 M | 4,168,635 / 3,294,881 / 1,137,720 / 197,357 후보 | 만든 코드가 남아 있지 않다 | — |
| Run2 pp MC (J/ψ PR, NP, ψ(2S) PR, NP) | 39.4 M, 38.3 M, 9.9 M, 0.9 M | 1,004,673 / 1,405,466 / 374,150 / 113,410 후보 | 〃 | — |

- Run3 선택은 따로 짠 코드 (OniaTree 에 RDataFrame 으로 직접 건 선택) 로도 세어 `SkimRun3.C` 와 같은 수가 나오는 것을 확인했습니다 (pp MC 40 만 사건, 60,883 후보).
- polarization 모드 (`POLARIZATION = True`) 도 기존 매크로와 내용이 같습니다 (PbPb 데이터·MC 20 만 사건).
- 시간 (`JOBS=16`): Run3 PbPb 데이터 약 25 분, Run3 pp 데이터 약 24 분, Run2 pp 데이터 약 9 분, Run2 PbPb 데이터 약 2 분, MC 는 표본마다 1–3 분. 디스크 읽기가 한계라서 `JOBS` 를 더 올려도 빨라지지 않습니다.

기존 스킴과 일부러 다르게 한 곳 (Run3):

- `HLTriggers`: 값을 채운다. 기존 MC·pp 스킴에서는 채워지지 않아 0 이었다 (PbPb 데이터 스킴은 원래 채워져 있어 같다).
- `Reco_mupl_whichGen`, `Reco_mumi_whichGen` (MC): 짝지어진 gen 뮤온 번호를 담는다. 기존에는 reco 뮤온 번호가 들어 있었다.
- `trigPrescale`: 0 (쓰지 않는 칸. 기존에는 초기화되지 않은 값).
- `Reco_QQ_MassErr` (pp): pp OniaTree 에 없는 branch 라서 0 을 쓴다. 기존 pp 스킴에는 초기화되지 않은 값 (−1.6e29) 이 들어 있다.

검증하면서 찾은 것 (입력이나 기존 파일 쪽의 문제):

1. **옛 Run2 스킴의 `recoQQsign` 이 일부 틀리다.** 옛 매크로 (`jpsi_2603/SkimTree_Event_*.C`) 는 부호를 저장된 순서가 아니라 입력 후보 번호 자리에 썼다. 앞 후보가 탈락한 사건에서는 다른 dimuon 의 부호가 들어간다. 2018 PbPb 데이터 스킴에서 dimuon 4,602,655 개 중 82,987 개 (1.80 %) 의 부호가 틀리다 (OniaTree 원본과 직접 대조해 확인). `psi2S_merged_5/0_datasets` 의 선택을 걸면 J/ψ 창 (2.6–3.5 GeV) OS dimuon 이 897,667 → 899,003 (+0.15 %), ψ(2S) 창 (3.3–4.1 GeV) 이 638,945 → 639,442 (+0.08 %) 로 바뀐다. 2017 pp 데이터 스킴에서는 48,398,942 개 중 48,739 개 (0.10 %) 가 틀리고, 같은 선택에서 J/ψ 창이 8,758,896 → 8,760,824 (+0.02 %), ψ(2S) 창이 1,652,490 → 1,652,092 (−0.02 %) 로 바뀐다. `SkimRun2.C` 는 맞는 자리에 쓴다.
2. **2023 PbPb 데이터 OniaTree (`data_new_acc_cut`, PromptReco v2) 에 같은 사건이 두 번 들어 있다.** 후보가 저장된 사건 119,218,217 개 중 275,915 개 (0.23 %, 후보 320,216 줄). run 374681–375823 의 34 개 run 에 흩어져 있고, 같은 PD 파일 안에서 겹치는 것과 다른 PD 파일 사이에서 겹치는 것 (예: PD0–PD5, PD1–PD18) 이 다 있다. 기존 스킴에도 똑같이 들어 있다. (run, LS) 목록은 `output/valid/check/Run3_PbPb2023_Data_duplicate_events.txt`. `DROP_DUPLICATES=True` 로 만들면 둘째부터를 뺀다 (기본값은 False = 기존 스킴과 같은 내용).
3. **기존 pp 2024 MC 스킴 (`OniaSkim_Run3_pp2024_MC_Jpsi_*_BinV5EffTight.root`) 은 내용이 맞지 않다.** 이 폴더의 코드로 만든 파일이 아니다. (a) 같은 후보가 1–15 번 (평균 2.15 번) 반복해 들어 있다. 반복 수는 pT, y, 질량과 무관하다. (b) dimuon 이 2 개 이상인 사건에서는 마지막 후보 하나만 들어 있다. 그래서 같은 선택으로 나와야 할 후보의 8.3 % (prompt) 가 없고, 그 대부분이 gen 과 짝지어진 후보다. 새 스킴 (prompt 1,560,679, nonprompt 1,414,146) 은 기존 파일의 서로 다른 후보 1,430,687 개를 모두 포함한다. 이 MC 스킴을 fit MC 로 쓰는 곳 (`jpsi_final/1_mother`) 은 새 스킴으로 바꾸는 편이 안전하다.
4. **pp 2024 데이터 OniaTree 1,532 개 중 2 개가 잘려 있다** (`…_141X_80.root` 109 MB, `…_141X_986.root` 226 MB. 2025-12-17 에 복사된 그대로). 열 수 없어 건너뛴다. 기존 pp 데이터 스킴도 이 두 파일이 빠진 채 만들어졌다 (같은 질량 창에서 후보 수가 새 스킴과 같다). 파일 1,431 개 중 2 개이므로 pp 데이터의 약 0.14 % 가 빠져 있는 셈이다. 101 개는 사건이 0 개인 빈 파일이다 (문제 아님).
5. **옛 Run2 PbPb MC 스킴의 `cBin`** 은 데이터의 HF 표로 계산되어 MC 의 `Centrality` 와 전혀 맞지 않았다 (같은 값 0 %). `SkimRun2.C` 는 MC 에서 OniaTree 의 `Centrality` 를 그대로 쓴다.
6. 2023 PbPb 데이터 OniaTree 는 인증 JSON 의 LS 35,620 개 중 35,411 개 (99.41 %) 를 담고 있다. 통째로 빠진 run 은 없고 18 개 run 에서 209 LS 가 없다 (`output/valid/check/Run3_PbPb2023_Data_missing_lumis.json`). OniaTree 단계에서 이미 질량 ≤ 4.2 GeV, dimuon pT ≥ 3 GeV, 전방 뮤온 pT > 2 GeV 가 걸려 있다 (확인 표의 "저장된 값의 범위" 에 보인다).

옛 코드에서 가져온 것과 뺀 것:

| 가져온 것 | 출처 |
|---|---|
| Run3 flat 트리의 branch 정의와 값 복사 (`onia_run3.hxx`) | `skim_pb` → `skim_5p36TeV_pp_PbPb/macros` (PsiROO `onia.hxx`, `onia_pb.hxx`) |
| 선택 조건 (OS, \|y\|, pT, VtxProb, 뮤온 종류·품질, acceptance, trigger 짝) | `Flattener_pb.C`, `FlattenerMC_pb.C`, `Flattener_pp.C`, `FlattenerMC_pp.C`, `selection.hxx`, `algo.hxx` |
| 2023 centrality 표, Ncoll | `centrality_pb.hxx` |
| polarization 각도 계산 | `onia_pb.hxx` |
| Run2 `mmepevt` 의 branch 와 선택, 2018 centrality 표 | `jpsi_2603/SkimTree_Event_*.C`, `cutsAndBin.h` |

뺀 것: 효율 branch 붙이기 (`AddEffBranches`, `EffMap`), 스킴 뒤 질량 나누기·조이기 (`SplitByMass`, `TightenSkim`: 이제 조건으로 바로 준다), T&P 가중치 (`tnp_weight_*.h`), event plane 목록 (`HiEvtPlaneList.h`), 쓰지 않는 읽기 함수.


## 11. trigger bit

조건의 `*_TRIG_BITS` 에 적는 번호입니다.

| 표본 | bit | path |
|---|---|---|
| Run3 PbPb 2023 데이터 (27 path) | 0 | HLT_HIL1DoubleMu0_MaxDr3p5_Open |
| | 1, 2, 3 | HLT_HIL1DoubleMu0, HLT_HIL1DoubleMu0_SQ, HLT_HIL2DoubleMu0_Open |
| | 4–14 | HLT_HIL2DoubleMu…, HLT_HIL3DoubleMu… (질량 창이 있는 path) |
| | 15–23 | HLT_HIL1SingleMu0_Open … HLT_HIL3SingleMu12 |
| | 24, 25, 26 | HLT_HIMinimumBiasHF1AND, …ZDC2nOR, …ZDC1nOR (MinBias) |
| Run3 pp 2024 | 1 | HLT_PPRefL1DoubleMu0 |
| Run2 PbPb 2018 | 12 | HLT_HIL3Mu0NHitQ10_L2Mu0_MAXdR3p5_M1to5 (J/ψ trigger) |
| Run2 pp 2017 | 3 | HLT_HIL1DoubleMu0 |

- Run3 PbPb 데이터의 path 목록은 `/data/Oniatree/PbPb2023/production_configs/hioniaanalyzer_PbPbPrompt_13_2_X_DATA_cfg.py` 에 있습니다.
- Run3 PbPb MC 는 path 목록이 데이터와 다릅니다 (14 개). MC 에 bit 를 요구할 때는 MC 의 목록을 확인해야 합니다.
- Run3 PbPb 스킴은 trigger 를 요구하지 않고 `HLTriggers`, `Reco_QQ_trig` 를 저장합니다. MinBias 요구는 뒤 단계 (`jpsi_final` 의 `PB_EVT_TRIG_MASK`) 에서 합니다.

## 12. 다른 서버나 내 컴퓨터로 옮길 때

1. 폴더 전체를 복사합니다 (`output/` 은 빼도 됩니다). git 저장소에서 받아도 같습니다.
2. `config/paths.conf` 의 경로를 고칩니다. 돌릴 표본의 줄만 맞으면 됩니다. 경로가 없는 표본은 그 표본을 고를 때만 멈춥니다. `REF_` 줄의 파일이 없으면 그 비교만 빠집니다.
3. ROOT 와 python3 가 있으면 됩니다. 다른 python 패키지는 쓰지 않습니다.
   - 돌려 본 것 (2026-12-25, 3 만 사건씩): ROOT 6.34 (C++20) 와 6.42 (C++23), python 3.8, 3.9, 3.12, 3.14. 같은 입력에서 두 ROOT 가 만든 스킴의 값이 모두 같았습니다. 매크로는 C++17 로도 컴파일됩니다.
   - ROOT 가 켜져 있으면 (6.30 이상) 그것을 씁니다. 켜져 있지 않으면 `config/root_env.sh` 가 conda 환경과 `thisroot.sh` 를 찾습니다. 못 찾으면 `paths.conf` 의 `ROOT_SETUP` 에 켜는 명령을 적습니다.
4. Linux 에서 확인했습니다. macOS 는 같은 방식 (bash, POSIX) 이지만 돌려 보지 못했습니다. Windows 는 WSL 안에서 돌립니다.
