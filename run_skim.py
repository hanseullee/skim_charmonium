#!/usr/bin/env python3
# =====================================================================================================================
# run_skim.py — OniaTree -> 스킴 파일.  표본을 골라 조건대로 스킴을 만들고, 만든 파일을 확인하는 표를 찍는다.
#
#   실행 (어느 폴더에서 돌려도 된다)
#     python3 run_skim.py                                         # 아래 '수정하는 곳' 의 값 그대로
#     python3 run_skim.py --dry-run                               # 명령과 조건만 찍고 실행하지 않는다
#     python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=test1 TEST_EVENTS=300000     # 표본 하나, 앞 30 만 사건만 (시험)
#     python3 run_skim.py SAMPLES='["Run3_PbPb2023_MC_*", "Run3_pp2024_MC_*"]' OUT_NAME=mc1  # 이름에 * 를 쓸 수 있다
#     python3 run_skim.py SAMPLES=all OUT_NAME=v1 JOBS=32                                    # paths.conf 의 표본 전부
#   조건을 바꿔서
#     python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=jpsi RUN3_PB.MASS_DATA='[2.6, 3.5]'   # 한 묶음의 한 칸
#     python3 run_skim.py SAMPLES='Run3_*_Data' OUT_NAME=glb MUON_MASK=10                            # 모든 묶음의 같은 칸
#     python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=tight RUN3_PB.EXTRA_CUT='pt >= 6.5 && pt1 > 3 && pt2 > 3'
#     python3 run_skim.py SAMPLES=Run3_PbPb2023_Data OUT_NAME=nodup DROP_DUPLICATES=True             # 두 번 들어 있는 사건을 뺀다
#   확인 표만 / 스킴만
#     python3 run_skim.py OUT_NAME=v1 SKIM=False                  # 이미 만든 스킴의 확인 표만 다시
#     python3 run_skim.py OUT_NAME=v1 CHECK=False                 # 확인 표 없이 스킴만
#   명령줄의 이름=값 은 아래 '수정하는 곳' 의 같은 이름을 덮어쓴다 (파일을 고치는 것과 같다).
#
#   입력   config/paths.conf                                       표본 이름 = OniaTree 경로
#   결과   output/<OUT_NAME>/OniaSkim_<표본>_<OUT_NAME>.root       스킴 파일 (Run3: 트리 skimOnia, Run2: 트리 mmepevt)
#          output/<OUT_NAME>/check/<표본>.txt, <표본>.png          확인 표 (화면에 찍히는 것과 같다) 와 확인 그림
#          끝나면 이 둘만 남는다. 어떤 조건으로 만들었는지는 스킴 파일 안에 적혀 있다 (보려면: root -l -b -q 'macros/ShowConfig.C("스킴.root")')
#          도는 동안에는 output/<OUT_NAME>/work/ 에 작업 파일 (컴파일 결과, chunk, 조건 파일, 로그) 이 생기고, 끝나면 지워진다.
#          실패한 표본의 작업 파일은 남는다 (로그를 보고, 다시 실행하면 이어서 한다)
#   코드   macros/SkimRun3.C, SkimRun2.C (스킴), MergeSkim.C (합치기), CheckSkim.C (확인).  조건의 뜻: macros/include/skim_cuts.hxx
#          config/skimtools.py (이 파일의 아래쪽이 부르는 것: 작업 나누기, 실행, 확인 표)
#   설명   README.md (요약), skimed_final_guide.md (설명서).  매크로를 손으로 하나씩 돌리는 방법은 설명서 9 절
# =====================================================================================================================
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "config"))
import runtools as T
import skimtools as K

# =====================================================================================================================
#  수정하는 곳
# =====================================================================================================================

# ---- [1] 스킴할 표본.  config/paths.conf 에 적힌 이름 (여러 개면 순서대로 돈다)
SAMPLES = ["Run3_PbPb2023_Data"]
#   예: ["Run3_PbPb2023_Data", "Run3_PbPb2023_MC_Jpsi_Prompt", "Run3_PbPb2023_MC_Jpsi_NonPrompt"]
#   예: ["Run3_PbPb2023_*"]            # 이름이 Run3_PbPb2023_ 로 시작하는 표본 모두
#   예: ["Run3_*_MC_*"]                # Run3 의 MC 모두
#   예: ["Run2_*"], ["all"]            # Run2 모두, paths.conf 의 표본 모두

# ---- [2] 저장 이름.  결과는 OUT_DIR/OUT_NAME/ 아래에 생긴다
OUT_NAME = "test2"                 # 예: "test1", "jpsi_m2p6_3p5", "glb_mu2p0"
OUT_DIR = "output"              # skimed_final 기준.
OVERWRITE = False               # 같은 이름의 스킴이 이미 있으면 멈춘다.  True 면 지우고 다시 만든다

# ---- [3] 실행 방법
JOBS = 16                       # 동시에 돌리는 작업 수.  디스크 읽기가 한계라서 16 안팎이 알맞다 (더 올려도 빨라지지 않는다)
CHUNK_EVENTS = 2000000          # 입력을 이 사건 수씩 잘라 따로 돌린 뒤 합친다
TEST_EVENTS = 0                 # 0 = 전체.  예: 300000 -> 표본마다 앞 30 만 사건만 (빠른 시험)
KEEP_CHUNKS = False             # False: 합친 뒤 chunk 파일을 지운다
KEEP_WORK = False               # False: 끝나면 작업 폴더 (output/<OUT_NAME>/work: 로그, 조건 파일, 컴파일 결과) 를 지운다.  True: 남긴다 (문제를 들여다볼 때)

# ---- [4] 할 일 (on / off)
SKIM = True                     # 스킴 만들기 (chunk 실행 + 합치기).  False 면 이미 만든 스킴을 쓴다
CHECK = True                    # 만든 스킴 확인 표.  False 면 건너뛴다
CHECK_DUPLICATES = True         #   확인에서 중복 사건 찾기 (데이터).  False 면 그 항목만 건너뛴다
DROP_DUPLICATES = False         # True: 데이터에 같은 사건 (run, LS, event) 이 두 번 들어 있으면 둘째부터를 뺀다 (합치기 전에)
DRY_RUN = False                 # True (또는 --dry-run) 면 명령과 조건만 찍는다

# ---- [5] 스킴 조건.  표본 종류마다 한 묶음이다.  바꾸려는 종류의 값만 고치면 된다
#      None = 그 조건을 쓰지 않는다.  값의 뜻은 첫 묶음 (RUN3_PB) 의 주석에 있고, 다른 묶음도 같다.
RUN3_PB = dict(                     # ============ Run3 PbPb 2023 (이름이 Run3_PbPb 로 시작하는 표본)
    # -- dimuon
    MASS_DATA     = [2.5, 4.4],     # 데이터의 질량 창 [GeV]: 하한 <= m < 상한.  예: [2.6, 3.5] (J/psi 만), [3.3, 4.4] (psi(2S) 만), None (창 없음)
                                    #   주의: 2023 PbPb 데이터 OniaTree 에는 2.4 ~ 4.2 GeV 만 들어 있다 (OniaTree 를 만들 때 mass <= 4.2 로 잘랐다).
                                    #         그래서 상한을 4.4 로 두어도 저장되는 범위는 2.5 ~ 4.2 이다. 4.2 위는 스킴 조건으로 되살릴 수 없다.
    MASS_MC       = None,           # MC 의 질량 창.  None = 창 없음 (효율 분자에 radiative tail 이 들어가야 한다).  예: [2.5, 4.4]
    SIGN          = "OS",           # "OS" 반대 부호만 | "SS" 같은 부호만 | "ALL" 모두 (Reco_QQ_sign 으로 구분)
    QQ_PT         = [0, 50],        # dimuon pT [GeV]: 하한 <= pT < 상한.  예: [3, 50], [6.5, 50]
    QQ_ABSY_MAX   = 2.4,            # |y| < 값
    VTXPROB_MIN   = 0.01,           # dimuon vertex 확률 > 값
    # -- 뮤온 (두 뮤온 모두)
    MUON_MASK     = 8,              # 뮤온 종류 (Reco_mu_SelectionType 의 bit): 8 = tracker, 2 = global, 10 = global + tracker, 0 = 요구 없음
    MU_NTRK_MIN   = 5,              # tracker layer 수 (nTrkWMea) > 값
    MU_NPIX_MIN   = 0,              # pixel layer 수 (nPixWMea) > 값
    MU_DXY_MAX    = 0.3,            # |dxy| < 값 [cm]
    MU_DZ_MAX     = 20.0,           # |dz| < 값 [cm]
    MU_ACC        = "step",         # acceptance 모양: "step" (아래 네 값) | "lowpt" (pp 저 pT 지도) | "run2" (2018 J/psi) | "none" (|eta| 만)
    MU_ETA_MAX    = 2.4,            #   |eta| < 값
    MU_ETA_SPLIT  = 1.6,            #   step: |eta| < 1.6 이면 pT > MU_PT_MID, 그 밖이면 pT > MU_PT_FWD
    MU_PT_MID     = 3.5,            #   예: 3.0
    MU_PT_FWD     = 1.5,            #   예: 2.0 (전방 뮤온 pT > 2 GeV)
    # -- 사건
    ZVTX_MAX      = 15.0,           # |zVtx| < 값 [cm]
    HIBIN         = [0, 180],       # centrality: 하한 <= hiBin < 상한 (hiBin = 2 x %).  예: [0, 200] (0-100 %), [20, 60] (10-30 %)
    RUN_RANGE     = None,           # 데이터의 run 범위 [처음, 끝] (둘 다 포함).  예: [374668, 375823]
    # -- trigger (bit 번호 목록.  적은 bit 중 하나라도 켜지면 통과)
    EVT_TRIG_BITS = None,           # 사건의 HLTriggers.        예: [24, 25, 26] (MinBias 세 path)
    QQ_TRIG_BITS  = None,           # dimuon 의 Reco_QQ_trig.   예: [0] (HLT_HIL1DoubleMu0_MaxDr3p5_Open 짝), [0, 1, 2, 3]
    MU_TRIG_BITS  = None,           # 두 뮤온 모두의 Reco_mu_trig
    # -- MC
    GEN_MATCH     = True,           # True: gen dimuon 과 짝지어진 후보만 (Reco_QQ_whichGen >= 0)
    WRITE_GEN     = True,           # True: gen dimuon 트리 skimOniaGen 도 쓴다 (효율·acceptance 의 분모)
    # -- 출력
    BRANCHES_DATA = "slim",         # 데이터에 쓸 branch: "slim" (분석이 읽는 34 개) | "full" (전부, 약 3 배 크기).  MC 는 항상 전부
    POLARIZATION  = False,          # True: cosHX, phiHX, cosCS, phiCS 와 event plane 각을 더 쓴다
    EP_INDEX      = -1,             #   POLARIZATION 일 때: -1 = rpAng 전체, 0 이상 = 그 번호의 event plane 하나 (epAngle, cosEP)
    # -- 추가 조건: 위에 없는 조건을 식으로 적는다.  쓸 수 있는 이름: mass pt y pt1 eta1 pt2 eta2 vtxProb ctau ctauErr ctau3D ctauErr3D zVtx hiBin
    EXTRA_CUT     = None,           # 예: "pt >= 3 && pt1 > 2 && pt2 > 2",  "abs(y) > 1.6",  "ctauErr > 0 && ctauErr < 0.3"   (pt1 = mu+, pt2 = mu-)
)

RUN3_PP = dict(                     # ============ Run3 pp 2024 (이름이 Run3_pp 로 시작하는 표본)
    MASS_DATA     = [2.5, 4.4],     # 예: None (창 없음. 기존 pp 스킴처럼 2.3 GeV 부터 Upsilon 영역까지 모두 저장, 크기 약 2 배)
                                    #   주의: pp 2024 데이터 OniaTree 에는 2.3 ~ 4.0 GeV 와 6 GeV 이상만 들어 있다 (4.0 ~ 6.0 은 없다).
                                    #         그래서 상한을 4.4 로 두어도 저장되는 범위는 2.5 ~ 4.0 이다.
    MASS_MC       = None,
    SIGN          = "OS",
    QQ_PT         = [0, 50],
    QQ_ABSY_MAX   = 2.4,
    VTXPROB_MIN   = 0.01,
    MUON_MASK     = 8,
    MU_NTRK_MIN   = 5,
    MU_NPIX_MIN   = 0,
    MU_DXY_MAX    = 0.3,
    MU_DZ_MAX     = 20.0,
    MU_ACC        = "lowpt",        # 기존 pp 스킴과 같은 저 pT 지도 (|eta| < 1.0: pT >= 3.3 ... |eta| >= 1.7: pT >= 1.0).  예: "step" (PbPb 와 같은 모양)
    MU_ETA_MAX    = 2.4,
    MU_ETA_SPLIT  = 1.6,            #   MU_ACC = "step" 일 때만 쓴다
    MU_PT_MID     = 3.5,
    MU_PT_FWD     = 1.5,
    ZVTX_MAX      = None,           # 예: 15.0
    HIBIN         = None,           # pp 에는 centrality 가 없다
    RUN_RANGE     = None,
    EVT_TRIG_BITS = None,
    QQ_TRIG_BITS  = [1],            # bit 1 = HLT_PPRefL1DoubleMu0.  dimuon 과 두 뮤온 모두에 요구한다
    MU_TRIG_BITS  = [1],
    GEN_MATCH     = False,          # 짝짓기를 요구하지 않는다 (짝 번호 Reco_QQ_whichGen 은 저장되므로 뒤 단계에서 고를 수 있다).  예: True
    WRITE_GEN     = True,
    BRANCHES_DATA = "full",         # 기존 pp 스킴과 같은 전체 branch.  예: "slim" (31 개)
    POLARIZATION  = False,
    EP_INDEX      = -1,
    EXTRA_CUT     = None,
)

RUN2_PB = dict(                     # ============ Run2 PbPb 2018 (이름이 Run2_PbPb 로 시작하는 표본).  출력 트리는 mmepevt
    MASS_DATA     = None,           # 기존 Run2 스킴은 질량 창이 없다 (뒤 단계에서 자른다).  예: [2.0, 5.0]
    MASS_MC       = None,
    SIGN          = "ALL",          # 같은 부호도 저장한다 (recoQQsign 으로 구분)
    QQ_PT         = None,
    QQ_ABSY_MAX   = None,
    VTXPROB_MIN   = 0.01,
    MUON_MASK     = 10,             # global + tracker (2018 hybrid soft 뮤온)
    MU_NTRK_MIN   = 5,
    MU_NPIX_MIN   = 0,
    MU_DXY_MAX    = 0.3,
    MU_DZ_MAX     = 20.0,
    MU_ACC        = "none",         # 기존 Run2 스킴은 acceptance 를 뒤 단계에서 건다.  예: "run2" (2018 J/psi trigger acceptance)
    MU_ETA_MAX    = None,           # 예: 2.4
    MU_ETA_SPLIT  = 1.6,
    MU_PT_MID     = 3.5,
    MU_PT_FWD     = 1.5,
    ZVTX_MAX      = None,           # 예: 15.0
    HIBIN         = None,           # 예: [0, 180].  cBin (Nominal 표) 으로 자른다.  cBinUp, cBinDown 도 같이 저장된다
    RUN_RANGE     = {"HIDoubleMuonPD_": [0, 327122]},   # 입력 파일 이름에 이 글자가 있으면 그 범위만.  J/psi trigger 사건이
                                    #   run 327123 부터는 DoubleMuonPsiPeri PD 에 있어, DoubleMuon PD 는 그 앞까지만 쓴다 (겹치지 않게)
    EVT_TRIG_BITS = [12],           # bit 12 = HLT_HIL3Mu0NHitQ10_L2Mu0_MAXdR3p5_M1to5 (2018 J/psi trigger)
    QQ_TRIG_BITS  = [12],
    MU_TRIG_BITS  = None,
    GEN_MATCH     = True,
    EXTRA_CUT     = None,
)

RUN2_PP = dict(                     # ============ Run2 pp 2017 (이름이 Run2_pp 로 시작하는 표본).  출력 트리는 mmepevt
    MASS_DATA     = None,
    MASS_MC       = None,
    SIGN          = "ALL",
    QQ_PT         = None,
    QQ_ABSY_MAX   = None,
    VTXPROB_MIN   = 0.01,
    MUON_MASK     = 10,
    MU_NTRK_MIN   = 5,
    MU_NPIX_MIN   = 0,
    MU_DXY_MAX    = 0.3,
    MU_DZ_MAX     = 20.0,
    MU_ACC        = "none",
    MU_ETA_MAX    = None,
    MU_ETA_SPLIT  = 1.6,
    MU_PT_MID     = 3.5,
    MU_PT_FWD     = 1.5,
    ZVTX_MAX      = None,
    HIBIN         = None,
    RUN_RANGE     = None,
    EVT_TRIG_BITS = [3],            # bit 3 = HLT_HIL1DoubleMu0 (2017 pp J/psi trigger)
    QQ_TRIG_BITS  = [3],
    MU_TRIG_BITS  = None,
    GEN_MATCH     = True,
    EXTRA_CUT     = None,
)


# =====================================================================================================================
#  수정할 필요 없는 곳: 값 읽기  (하는 일은 config/skimtools.py 에 있다)
# =====================================================================================================================
T.cli_overrides(globals())                      # 명령줄의 이름=값 으로 위의 값을 덮어쓴다
chosen = K.setup(globals())                     # 위의 값을 읽고 확인한다 (표본 이름, 조건 이름의 오타) -> 돌릴 표본 목록

# =====================================================================================================================
#  실행 줄
# =====================================================================================================================
failed, summaries = [], []
for sample in chosen:
    if SKIM and not K.skim_one(sample):         # 조건 파일 -> chunk 실행 -> 합치기
        failed.append(sample)
        continue
    if CHECK:                                   # 확인 표를 찍고 output/<OUT_NAME>/check/<표본>.txt 에 저장한다
        summary, problems = K.check_one(sample)
        if summary:
            summaries.append(summary)
    K.clean_work(sample)                        # 끝난 표본의 작업 파일 (로그, 조건 파일, chunk 기록) 을 지운다.  KEEP_WORK = True 면 남긴다
sys.exit(K.finish(failed, summaries))
