// =====================================================================================
// SkimRun3.C — Run3 (5.36 TeV) OniaTree -> skimOnia.   pp 2024, PbPb 2023 / 데이터, MC 공통.
//   root -l -b -q 'SkimRun3.C'
//   root -l -b -q 'SkimRun3.C("Run3_PbPb2023_MC_Jpsi_Prompt")'                  # 표본만 바꿔서
//   root -l -b -q 'SkimRun3.C("Run3_PbPb2023_Data", "", 0, 30000)'              # 앞 3 만 사건만 (둘째 인자 = 출력 파일. 비우면 자동 이름)
// =====================================================================================
#include "include/skim_job.hxx"
// =====================================================================================
//  수정하는 곳  (손으로 돌릴 때 쓰는 값이다.  run_skim.py 로 돌리면 run_skim.py 의 값이 대신 쓰인다)
// =====================================================================================

// ---- [1] 입력.  config/paths.conf 에 적힌 표본 이름.  그 표본의 파일을 모두 적힌 순서대로 이어 읽는다
const std::string SAMPLE = "Run3_PbPb2023_Data";
//   예: "Run3_PbPb2023_MC_Jpsi_Prompt", "Run3_PbPb2023_MC_Jpsi_NonPrompt", "Run3_pp2024_Data", "Run3_pp2024_MC_Jpsi_Prompt"
// const std::string INPUT_FILES = "/data/Oniatree/PbPb2023/data_new_acc_cut/data_HIRun2023A_PromptReco_v2/HIRun2023A_PromptReco_v2_HIPhysicsRawPrime0.root";
const std::string PATHS_CONF = "../config/paths.conf";      // 표본 이름을 찾는 곳 (macros 폴더 기준)

// ---- [2] 출력.  OUT_DIR 폴더에, 조건을 담은 이름으로 생긴다 (예: OniaSkim_<SAMPLE>_isMC0_m2p5_4p4_..._All_<날짜>.root)
const std::string OUT_DIR = "../output/manual";
// const std::string OUTPUT_FILE = "../output/manual/my_skim.root";      // 이름을 직접 정할 때

// ---- [3] 사건 범위 [FIRST_EVENT, LAST_EVENT).  이어 읽은 입력 전체에서 센 번호다
const Long64_t FIRST_EVENT = 0;
const Long64_t LAST_EVENT = -1;          // -1 = 끝까지.  예: 30000 -> 앞 3 만 사건만 (빠른 시험)

// ---- [4] 스킴 조건.  NONE = 그 조건을 쓰지 않는다.  범위와 목록은 { } 안에 적는다 (예: {2.5, 4.4})
void Skim::Conditions::PbPb() {                // ============ Run3 PbPb 2023 (SAMPLE 이 Run3_PbPb 로 시작할 때)
    // -- dimuon
    MASS_DATA     = {2.5, 4.4};   // 데이터의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.6, 3.5} (J/psi 만), NONE (창 없음).  OniaTree 에는 2.4 ~ 4.2 만 들어 있다
    MASS_MC       = NONE;         // MC 의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.5, 4.4}, NONE (창 없음: 효율 분자에 radiative tail 이 들어가야 한다)
    SIGN          = "OS";         // dimuon 부호: "OS" = 반대 부호만, "SS" = 같은 부호만, "ALL" = 모두
    QQ_PT         = {0, 50};      // dimuon pT 범위 [GeV]: 하한 <= pT < 상한.  예: {0, 50}, {6.5, 50}
    QQ_ABSY_MAX   = 2.4;          // dimuon |y| 상한: |y| < 값.  예: 2.4, 1.6
    VTXPROB_MIN   = 0.01;         // dimuon vertex 확률 하한: VtxProb > 값.  예: 0.01
    // -- 뮤온 (두 뮤온 모두)
    MUON_MASK     = 8;            // 뮤온 종류: 8 = tracker, 2 = global, 10 = global + tracker, 0 = 요구 없음
    MU_NTRK_MIN   = 5;            // 뮤온의 tracker layer 수 하한: nTrkWMea > 값.  예: 5
    MU_NPIX_MIN   = 0;            // 뮤온의 pixel layer 수 하한: nPixWMea > 값.  예: 0
    MU_DXY_MAX    = 0.3;          // 뮤온의 |dxy| 상한 [cm]: |dxy| < 값.  예: 0.3
    MU_DZ_MAX     = 20;           // 뮤온의 |dz| 상한 [cm]: |dz| < 값.  예: 20
    MU_ACC        = "step";       // 뮤온 acceptance 모양: "step" = 아래 네 값, "lowpt" = pp 저 pT 지도, "run2" = 2018 J/psi, "none" = |eta| 만
    MU_ETA_MAX    = 2.4;          // 뮤온의 |eta| 상한: |eta| < 값.  예: 2.4
    MU_ETA_SPLIT  = 1.6;          // step 의 |eta| 경계 (MU_ACC = "step" 일 때만 쓴다).  예: 1.6
    MU_PT_MID     = 3.5;          // step: |eta| 가 경계보다 작은 뮤온의 pT 하한 [GeV].  예: 3.5, 3.0
    MU_PT_FWD     = 1.5;          // step: 그 밖의 (전방) 뮤온의 pT 하한 [GeV].  예: 1.5, 2.0
    // -- 사건
    ZVTX_MAX      = 15;           // 사건의 |zVtx| 상한 [cm]: |zVtx| < 값.  예: 15
    HIBIN         = {0, 180};     // centrality 범위: 하한 <= hiBin < 상한 (hiBin = 2 x %).  예: {0, 180} (0-90 %), {20, 60} (10-30 %)
    RUN_RANGE     = NONE;         // 데이터의 run 범위 (처음과 끝 포함).  예: {374322, 375823}
    // -- trigger (bit 번호.  적은 bit 중 하나라도 켜지면 통과)
    EVT_TRIG_BITS = NONE;         // 사건의 HLT bit (HLTriggers).  예: {24, 25, 26} (MinBias 세 path)
    QQ_TRIG_BITS  = NONE;         // dimuon 의 trigger 짝 bit (Reco_QQ_trig).  예: {0} (HLT_HIL1DoubleMu0_MaxDr3p5_Open), {0, 1, 2, 3}
    MU_TRIG_BITS  = NONE;         // 두 뮤온 모두의 trigger 짝 bit (Reco_mu_trig).  예: {0}
    // -- MC
    GEN_MATCH     = true;         // MC 의 gen 짝: true = gen dimuon 과 짝지어진 후보만 (Reco_QQ_whichGen >= 0), false = 모두
    WRITE_GEN     = true;         // MC 의 gen 트리: true = skimOniaGen 도 쓴다 (효율·acceptance 의 분모), false = 쓰지 않는다
    // -- 출력
    BRANCHES_DATA = "slim";       // 데이터에 쓸 branch: "slim" = 분석이 읽는 34 개, "full" = 전부 (약 3 배 크기).  MC 는 항상 전부
    POLARIZATION  = false;        // polarization 각도: true = cosHX, phiHX, cosCS, phiCS 와 event plane 각을 더 쓴다, false = 쓰지 않는다
    EP_INDEX      = -1;           // POLARIZATION 일 때의 event plane: -1 = rpAng 전체, 0 이상 = 그 번호 하나.  예: -1, 8
    // -- 추가 조건: 위에 없는 조건을 식으로.  쓸 수 있는 이름: mass pt y pt1 eta1 pt2 eta2 vtxProb ctau ctauErr ctau3D ctauErr3D zVtx hiBin
    EXTRA_CUT     = NONE;         // 추가 조건 식 (pt1 = mu+, pt2 = mu-).  예: "pt >= 3 && pt1 > 2 && pt2 > 2", "abs(y) > 1.6"
}

void Skim::Conditions::pp() {                  // ============ Run3 pp 2024 (SAMPLE 이 Run3_pp 로 시작할 때)
    // -- dimuon
    MASS_DATA     = {2.5, 4.4};   // 데이터의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.6, 3.5} (J/psi 만), NONE (창 없음).  OniaTree 에는 2.3 ~ 4.0 과 6 이상만 들어 있다
    MASS_MC       = NONE;         // MC 의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.5, 4.4}, NONE (창 없음)
    SIGN          = "OS";         // dimuon 부호: "OS" = 반대 부호만, "SS" = 같은 부호만, "ALL" = 모두
    QQ_PT         = {0, 50};      // dimuon pT 범위 [GeV]: 하한 <= pT < 상한.  예: {0, 50}, {6.5, 50}
    QQ_ABSY_MAX   = 2.4;          // dimuon |y| 상한: |y| < 값.  예: 2.4, 1.6
    VTXPROB_MIN   = 0.01;         // dimuon vertex 확률 하한: VtxProb > 값.  예: 0.01
    // -- 뮤온 (두 뮤온 모두)
    MUON_MASK     = 8;            // 뮤온 종류: 8 = tracker, 2 = global, 10 = global + tracker, 0 = 요구 없음
    MU_NTRK_MIN   = 5;            // 뮤온의 tracker layer 수 하한: nTrkWMea > 값.  예: 5
    MU_NPIX_MIN   = 0;            // 뮤온의 pixel layer 수 하한: nPixWMea > 값.  예: 0
    MU_DXY_MAX    = 0.3;          // 뮤온의 |dxy| 상한 [cm]: |dxy| < 값.  예: 0.3
    MU_DZ_MAX     = 20;           // 뮤온의 |dz| 상한 [cm]: |dz| < 값.  예: 20
    MU_ACC        = "lowpt";      // 뮤온 acceptance 모양: "lowpt" = pp 저 pT 지도 (|eta| < 1.0: pT >= 3.3 ... |eta| >= 1.7: pT >= 1.0), "step" = 아래 네 값, "none" = |eta| 만
    MU_ETA_MAX    = 2.4;          // 뮤온의 |eta| 상한: |eta| < 값.  예: 2.4
    MU_ETA_SPLIT  = 1.6;          // step 의 |eta| 경계 (MU_ACC = "step" 일 때만 쓴다).  예: 1.6
    MU_PT_MID     = 3.5;          // step: |eta| 가 경계보다 작은 뮤온의 pT 하한 [GeV].  예: 3.5, 3.0
    MU_PT_FWD     = 1.5;          // step: 그 밖의 (전방) 뮤온의 pT 하한 [GeV].  예: 1.5, 2.0
    // -- 사건
    ZVTX_MAX      = NONE;         // 사건의 |zVtx| 상한 [cm]: |zVtx| < 값.  예: 15, NONE (쓰지 않음)
    HIBIN         = NONE;         // centrality 범위.  pp 에는 centrality 가 없어 NONE 으로 둔다
    RUN_RANGE     = NONE;         // 데이터의 run 범위 (처음과 끝 포함).  예: {387474, 387721}
    // -- trigger
    EVT_TRIG_BITS = NONE;         // 사건의 HLT bit (HLTriggers).  예: {1} (HLT_PPRefL1DoubleMu0)
    QQ_TRIG_BITS  = {1};          // dimuon 의 trigger 짝 bit (Reco_QQ_trig): 1 = HLT_PPRefL1DoubleMu0.  예: {1}
    MU_TRIG_BITS  = {1};          // 두 뮤온 모두의 trigger 짝 bit (Reco_mu_trig): 1 = HLT_PPRefL1DoubleMu0.  예: {1}
    // -- MC
    GEN_MATCH     = false;        // MC 의 gen 짝: true = gen dimuon 과 짝지어진 후보만, false = 모두 (짝 번호 Reco_QQ_whichGen 은 저장된다)
    WRITE_GEN     = true;         // MC 의 gen 트리: true = skimOniaGen 도 쓴다 (효율·acceptance 의 분모), false = 쓰지 않는다
    // -- 출력
    BRANCHES_DATA = "full";       // 데이터에 쓸 branch: "full" = 전부 (기존 pp 스킴과 같다), "slim" = 분석이 읽는 31 개.  MC 는 항상 전부
    POLARIZATION  = false;        // polarization 각도: true = cosHX, phiHX, cosCS, phiCS 를 더 쓴다, false = 쓰지 않는다
    EP_INDEX      = -1;           // POLARIZATION 일 때의 event plane (pp 에서는 쓰지 않는다).  예: -1
    // -- 추가 조건
    EXTRA_CUT     = NONE;         // 추가 조건 식 (pt1 = mu+, pt2 = mu-).  예: "pt >= 3 && pt1 > 2 && pt2 > 2"
}

// =====================================================================================
//  수정할 필요 없는 곳
// =====================================================================================
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <sstream>
#include "TChain.h"
#include "TFile.h"
#include "TH1D.h"
#include "TLeaf.h"
#include "TNamed.h"
#include "TStopwatch.h"
#include "TTree.h"

#include "include/skim_cuts.hxx"
#include "include/onia_run3.hxx"

namespace {

// 구조체의 배열 크기 (1000) 를 넘는 사건이 있는 파일이면 멈춘다 (넘치면 메모리가 깨진다).
bool sizesFit(TTree* tree) {
    for (const char* name : {"Reco_QQ_size", "Reco_mu_size", "Gen_QQ_size", "Gen_mu_size"}) {
        TLeaf* leaf = tree->GetLeaf(name);
        if (leaf && leaf->GetMaximum() > __MAXCAND__) {
            std::cerr << "[SkimRun3] " << name << " 의 최대값 " << leaf->GetMaximum() << " 이 배열 크기 " << __MAXCAND__
                      << " 보다 크다. include/onia_run3.hxx 의 __MAXCAND__ 를 늘려야 한다" << std::endl;
            return false;
        }
    }
    return true;
}

// skimOnia 의 한 줄 (flat) 에서 조건 비교에 쓰는 값만 뽑는다.
void fillCand(Skim::Cand& c, const DataFormat::oniaTreeFlat& f, int whichGen, int hiBin) {
    c.mass = f.Reco_QQ_4mom_m;      c.pt = f.Reco_QQ_4mom_pt;       c.y = f.Reco_QQ_4mom_y;
    c.sign = f.Reco_QQ_sign;        c.vtxProb = f.Reco_QQ_VtxProb;  c.whichGen = whichGen;
    c.qqTrig = f.Reco_QQ_trig;      c.trig1 = f.Reco_mu_trig_mupl;  c.trig2 = f.Reco_mu_trig_mumi;
    c.pt1 = f.Reco_mu_4mom_pt_mupl; c.eta1 = f.Reco_mu_4mom_eta_mupl;
    c.pt2 = f.Reco_mu_4mom_pt_mumi; c.eta2 = f.Reco_mu_4mom_eta_mumi;
    c.sel1 = f.Reco_mu_SelectionType_mupl;  c.sel2 = f.Reco_mu_SelectionType_mumi;
    c.nTrk1 = f.Reco_mu_nTrkWMea_mupl;      c.nTrk2 = f.Reco_mu_nTrkWMea_mumi;
    c.nPix1 = f.Reco_mu_nPixWMea_mupl;      c.nPix2 = f.Reco_mu_nPixWMea_mumi;
    c.dxy1 = f.Reco_mu_dxy_mupl;    c.dxy2 = f.Reco_mu_dxy_mumi;
    c.dz1 = f.Reco_mu_dz_mupl;      c.dz2 = f.Reco_mu_dz_mumi;
    c.ctau = f.Reco_QQ_ctau;        c.ctauErr = f.Reco_QQ_ctauErr;
    c.ctau3D = f.Reco_QQ_ctau3D;    c.ctauErr3D = f.Reco_QQ_ctauErr3D;
    c.zVtx = f.zVtx;                c.hiBin = hiBin;
}

struct LumiCount { Long64_t nEvents = 0, nPass = 0, nCand = 0; };

}  // namespace

// 인자는 모두 선택이다. 비우면 맨 위 '수정하는 곳' 의 값을 쓴다 (첫 사건, 끝 사건의 -2 = 맨 위의 값).
int SkimRun3(std::string inputFiles = "", std::string outputFile = "", Long64_t firstEntry = -2, Long64_t lastEntry = -2,
             std::string cutFile = "") {
    using namespace DataFormat;
    using std::cout;
    using std::endl;
    TStopwatch timer;
    timer.Start();

    // ---------------------------------------------------------------- 할 일 정하기: 입력, 출력, 사건 범위, 조건
    //   run_skim.py 가 부르면 받은 인자 그대로, 손으로 돌리면 맨 위 '수정하는 곳' 의 값 (include/skim_job.hxx)
    //   ::INPUT_FILES, ::OUTPUT_FILE 은 맨 위에서 주석을 풀었으면 그 값, 주석이면 빈 값이다
    Skim::HandSettings hand{SAMPLE, ::INPUT_FILES, OUT_DIR, ::OUTPUT_FILE, FIRST_EVENT, LAST_EVENT, PATHS_CONF, {}, {}};
    hand.pbpb.PbPb();          // 맨 위의 조건 묶음 두 개를 채운다
    hand.pp.pp();
    Skim::Job job;
    if (!Skim::prepareJob(job, "SkimRun3", inputFiles, outputFile, firstEntry, lastEntry, cutFile, hand)) return 1;
    Skim::Cuts& cuts = job.cuts;
    outputFile = job.output;
    Skim::ExtraCut extraCut;
    if (!extraCut.init(cuts.extraCut)) return 1;
    Skim::Cuts genCuts = cuts;          // gen 트리는 HLT 조건을 보지 않는다
    genCuts.evtTrigMask = 0;
    const bool isMC = cuts.isMC, isPbPb = cuts.isPbPb;

    // ---------------------------------------------------------------- 입력: 파일을 순서대로 이어 읽는다
    TChain chain("hionia/myTree");
    for (size_t i = 0; i < job.files.size(); ++i) {
        if (job.byHand) chain.Add(job.files[i].c_str(), job.entries[i]);     // 사건 수는 이미 세었다
        else chain.Add(job.files[i].c_str());
    }
    const Long64_t nTotal = chain.GetEntries();
    firstEntry = job.first;
    lastEntry = job.last;
    if (lastEntry < 0 || lastEntry > nTotal) lastEntry = nTotal;
    if (firstEntry > lastEntry) firstEntry = lastEntry;
    cout << "[SkimRun3] input " << (job.byHand ? job.sample : inputFiles) << "  (" << chain.GetNtrees() << " files, " << nTotal << " events)" << endl;
    cout << "[SkimRun3] entries [" << firstEntry << ", " << lastEntry << ")  " << (isPbPb ? "PbPb" : "pp") << (isMC ? " MC" : " data")
         << "  cuts " << job.where << endl;

    oniaTreeMC in;                      // 데이터도 이 구조체로 읽는다 (gen 부분은 쓰지 않는다)
    EventVars ev;
    OniaReader reader;
    if (nTotal > 0) {
        reader.bindReco(in, ev, &chain, cuts.polarization, !isMC && cuts.slim);   // 데이터 slim: 필요한 branch 만 읽는다
        if (isMC) reader.bindGen(in, &chain);
        if (isPbPb && !reader.hasHF) { std::cerr << "[SkimRun3] SumET_HF branch 가 없다: centrality 를 계산할 수 없다" << endl; return 1; }
    }

    // ---------------------------------------------------------------- 출력
    TFile* fout = TFile::Open(outputFile.c_str(), "recreate");
    if (!fout || fout->IsZombie()) { std::cerr << "[SkimRun3] 출력 파일을 만들 수 없다: " << outputFile << endl; return 1; }

    oniaTreeFlatMCReco flat;            // 데이터는 oniaTreeFlat 부분만 쓴다
    EventExtra extra;
    PolExtra pol;
    pol.epIndex = cuts.epIndex;
    pol.hasEP = reader.hasEP;

    TTree* tout = new TTree("skimOnia", "dimuon candidates (one row per candidate)");
    if (isMC) flat.setTree(tout);                                  // MC: 모든 branch + gen 짝
    else if (cuts.slim) setSlimTree(tout, flat, extra, isPbPb);    // 데이터 slim
    else flat.oniaTreeFlat::setTree(tout);                         // 데이터 full
    if (isPbPb && (isMC || !cuts.slim)) extra.setTree(tout, isMC); // PbPb: hiBin, (MC) Ncoll, weight
    if (cuts.polarization) pol.setTree(tout);

    oniaTreeFlatMCGen flatGen;
    float genY = 0.f;
    TTree* tgen = nullptr;
    if (isMC && cuts.writeGen) {
        tgen = new TTree("skimOniaGen", "gen dimuons (one row per gen dimuon)");
        tgen->Branch("eventNb", &in.eventNb);
        tgen->Branch("zVtx", &in.zVtx);
        flatGen.setTree(tgen);
        tgen->Branch("Gen_QQ_4mom_y", &genY, "Gen_QQ_4mom_y/F");
        if (isPbPb) extra.setTree(tgen, true);
        if (cuts.polarization) pol.setTree(tgen);
    }

    TH1D* hCut = Skim::makeCutflow();
    TH1D* hHiBin = nullptr;
    TH1D* hHiBinDiff = nullptr;
    if (isPbPb) {
        hHiBin = new TH1D("hHiBin", "table hiBin (events passing run, HLT, zVtx);hiBin;events", 200, 0, 200);
        hHiBinDiff = new TH1D("hHiBinDiff", "table hiBin - OniaTree Centrality;#Delta hiBin;events", 41, -20.5, 20.5);
    }
    std::map<ULong64_t, LumiCount> lumis;   // (run << 32 | LS) -> 수.  데이터만

    // ---------------------------------------------------------------- 사건 loop
    Skim::Cand cand;
    int treeNumber = -1;
    ULong64_t lastKey = 0;
    LumiCount* lastLumi = nullptr;
    const Long64_t nRun = lastEntry - firstEntry;
    const Long64_t reportEvery = std::max<Long64_t>(nRun / 10, 200000);
    for (Long64_t entry = firstEntry; entry < lastEntry; ++entry) {
        if ((entry - firstEntry) % reportEvery == 0) {
            cout << "  " << (entry - firstEntry) << " / " << nRun << "  (" << int(timer.RealTime()) << " s)" << endl;
            timer.Continue();
        }
        chain.GetEntry(entry);
        if (chain.GetTreeNumber() != treeNumber) {       // 새 파일: 배열 크기 확인, 파일마다 다른 run 범위가 있으면 고른다
            treeNumber = chain.GetTreeNumber();
            if (!sizesFit(chain.GetTree())) return 1;
            cuts.selectRunRange(chain.GetFile()->GetName());
        }
        reader.afterGetEntry(in);
        hCut->Fill(Skim::kEvents);

        // 1) 사건 조건
        int hiBin = -1;
        if (isPbPb) {
            extra.setEvent(ev, isMC);
            hiBin = extra.hiBin;
        }
        LumiCount* lumi = nullptr;
        if (!isMC) {
            const ULong64_t key = (ULong64_t(in.runNb) << 32) | in.LS;
            if (key != lastKey || !lastLumi) { lastLumi = &lumis[key]; lastKey = key; }   // 같은 LS 가 이어지면 다시 찾지 않는다
            lumi = lastLumi;
            ++lumi->nEvents;
        }
        const int evFail = Skim::firstFailedEvent(cuts, in.runNb, in.HLTriggers, in.zVtx, hiBin);
        for (int s = Skim::kEvtRun; s <= Skim::kEvtHiBin && s != evFail; ++s) hCut->Fill(s);
        if (isPbPb && (evFail < 0 || evFail == Skim::kEvtHiBin)) {
            hHiBin->Fill(hiBin);
            hHiBinDiff->Fill(hiBin - ev.Centrality);
        }
        if (isMC && isPbPb) {
            extra.Ncoll = Cent2023::ncoll(hiBin);
            extra.weight = extra.Ncoll * in.Gen_weight;
        }
        if (cuts.polarization) pol.setEvent(ev);

        // 2) MC: gen dimuon (HLT 조건 없이)
        if (tgen && Skim::firstFailedEvent(genCuts, in.runNb, in.HLTriggers, in.zVtx, hiBin) < 0) {
            for (int iGen = 0; iGen < in.Gen_QQ_size; ++iGen) {
                const short gpl = in.Gen_QQ_mupl_idx[iGen], gmi = in.Gen_QQ_mumi_idx[iGen];
                if (gpl < 0 || gmi < 0 || gpl >= in.Gen_mu_size || gmi >= in.Gen_mu_size) continue;
                flatGen.copyVal(in, iGen);
                genY = rapidity(flatGen.Gen_QQ_4mom_pt, flatGen.Gen_QQ_4mom_eta, flatGen.Gen_QQ_4mom_phi, flatGen.Gen_QQ_4mom_m);
                if (cuts.polarization)
                    polarizationAngles(flatGen.Gen_QQ_4mom_pt, flatGen.Gen_QQ_4mom_eta, flatGen.Gen_QQ_4mom_phi, flatGen.Gen_QQ_4mom_m,
                                       flatGen.Gen_mupl_4mom_pt, flatGen.Gen_mupl_4mom_eta, flatGen.Gen_mupl_4mom_phi, flatGen.Gen_mupl_4mom_m, pol);
                tgen->Fill();
            }
        }
        if (evFail >= 0) continue;
        if (lumi) ++lumi->nPass;

        // 3) 후보 조건
        bool stored = false;
        for (int iQQ = 0; iQQ < in.Reco_QQ_size; ++iQQ) {
            const short ipl = in.Reco_QQ_mupl_idx[iQQ], imi = in.Reco_QQ_mumi_idx[iQQ];
            if (ipl < 0 || imi < 0 || ipl >= in.Reco_mu_size || imi >= in.Reco_mu_size) continue;
            if (isMC) flat.copyVal(in, iQQ);
            else flat.oniaTreeFlat::copyVal(in, iQQ);
            fillCand(cand, flat, isMC ? in.Reco_QQ_whichGen[iQQ] : -1, hiBin);
            const int fail = Skim::firstFailedCand(cuts, cand, extraCut);
            Skim::fillCandCutflow(hCut, fail);
            if (fail >= 0) continue;
            if (cuts.polarization)
                polarizationAngles(flat.Reco_QQ_4mom_pt, flat.Reco_QQ_4mom_eta, flat.Reco_QQ_4mom_phi, flat.Reco_QQ_4mom_m,
                                   flat.Reco_mu_4mom_pt_mupl, flat.Reco_mu_4mom_eta_mupl, flat.Reco_mu_4mom_phi_mupl, flat.Reco_mu_4mom_m_mupl, pol);
            tout->Fill();
            stored = true;
            if (lumi) ++lumi->nCand;
        }
        if (stored) hCut->Fill(Skim::kEvtStored);
    }

    // ---------------------------------------------------------------- 쓰기
    fout->cd();
    if (!isMC) {
        UInt_t run = 0, ls = 0;
        Long64_t nEvents = 0, nPass = 0, nCand = 0;
        TTree* tl = new TTree("skimLumi", "(run, LS) bookkeeping: events read, events passing the event cuts, stored candidates");
        tl->Branch("run", &run, "run/i");
        tl->Branch("ls", &ls, "ls/i");
        tl->Branch("nEvents", &nEvents, "nEvents/L");
        tl->Branch("nPass", &nPass, "nPass/L");
        tl->Branch("nCand", &nCand, "nCand/L");
        for (const auto& kv : lumis) {
            run = UInt_t(kv.first >> 32);
            ls = UInt_t(kv.first & 0xffffffffULL);
            nEvents = kv.second.nEvents;
            nPass = kv.second.nPass;
            nCand = kv.second.nCand;
            tl->Fill();
        }
    }
    TNamed("skimConfig", job.configText(lastEntry - firstEntry).c_str()).Write();     // 이 스킴을 만든 조건 (손으로 돌렸으면 입력 목록도)
    fout->Write();
    cout << "[SkimRun3] done: " << Long64_t(hCut->GetBinContent(Skim::kEvents + 1)) << " events -> " << tout->GetEntries() << " candidates";
    if (tgen) cout << ", " << tgen->GetEntries() << " gen dimuons";
    cout << " in " << outputFile << "  (" << int(timer.RealTime()) << " s)" << endl;
    fout->Close();
    return 0;   // root -q 는 이 값을 종료 코드로 쓴다
}
