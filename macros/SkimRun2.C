// =====================================================================================
// SkimRun2.C — Run2 (5.02 TeV) OniaTree -> mmepevt.   pp 2017, PbPb 2018 / 데이터, MC 공통.
//   root -l -b -q 'SkimRun2.C'
//   root -l -b -q 'SkimRun2.C("Run2_PbPb2018_MC_Jpsi_Prompt")'                  # 표본만 바꿔서
//   root -l -b -q 'SkimRun2.C("Run2_PbPb2018_Data", "", 0, 30000)'              # 앞 3 만 사건만 (둘째 인자 = 출력 파일. 비우면 자동 이름)
// =====================================================================================
#include "include/skim_job.hxx"
// =====================================================================================
//  수정하는 곳  (손으로 돌릴 때 쓰는 값이다.  run_skim.py 로 돌리면 run_skim.py 의 값이 대신 쓰인다)
// =====================================================================================

// ---- [1] 입력.  config/paths.conf 에 적힌 표본 이름.  그 표본의 파일을 모두 적힌 순서대로 이어 읽는다
const std::string SAMPLE = "Run2_PbPb2018_Data";
//   예: "Run2_PbPb2018_MC_Jpsi_Prompt", "Run2_PbPb2018_MC_Psi2S_NonPrompt", "Run2_pp2017_Data", "Run2_pp2017_MC_Jpsi_Prompt"
// const std::string INPUT_FILES = "/data/Oniatree/miniAOD/OniaTree_miniAOD_HIDoubleMuonPsiPeriPD_addQVect_merged.root";
const std::string PATHS_CONF = "../config/paths.conf";      // 표본 이름을 찾는 곳 (macros 폴더 기준)

// ---- [2] 출력.  OUT_DIR 폴더에, 조건을 담은 이름으로 생긴다 (예: OniaSkim_<SAMPLE>_isMC0_m2p5_4p4_..._All_<날짜>.root)
const std::string OUT_DIR = "../output/manual";
// const std::string OUTPUT_FILE = "../output/manual/my_skim.root";      // 이름을 직접 정할 때

// ---- [3] 사건 범위 [FIRST_EVENT, LAST_EVENT).  이어 읽은 입력 전체에서 센 번호다
const Long64_t FIRST_EVENT = 0;
const Long64_t LAST_EVENT = -1;          // -1 = 끝까지.  예: 30000 -> 앞 3 만 사건만 (빠른 시험)

// ---- [4] 스킴 조건.  NONE = 그 조건을 쓰지 않는다.  범위와 목록은 { } 안에 적는다 (예: {2.5, 4.4})
void Skim::Conditions::PbPb() {                // ============ Run2 PbPb 2018 (SAMPLE 이 Run2_PbPb 로 시작할 때)
    MASS_DATA     = NONE;         // 데이터의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.0, 5.0}, NONE (창 없음: 기존 Run2 스킴과 같다)
    MASS_MC       = NONE;         // MC 의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.0, 5.0}, NONE (창 없음)
    SIGN          = "ALL";        // dimuon 부호: "ALL" = 모두 (recoQQsign 으로 구분), "OS" = 반대 부호만, "SS" = 같은 부호만
    QQ_PT         = NONE;         // dimuon pT 범위 [GeV]: 하한 <= pT < 상한.  예: {0, 50}, NONE (쓰지 않음)
    QQ_ABSY_MAX   = NONE;         // dimuon |y| 상한: |y| < 값.  예: 2.4, NONE (쓰지 않음)
    VTXPROB_MIN   = 0.01;         // dimuon vertex 확률 하한: VtxProb > 값.  예: 0.01
    MUON_MASK     = 10;           // 뮤온 종류: 10 = global + tracker (2018 hybrid soft 뮤온), 8 = tracker, 2 = global
    MU_NTRK_MIN   = 5;            // 뮤온의 tracker layer 수 하한: nTrkWMea > 값.  예: 5
    MU_NPIX_MIN   = 0;            // 뮤온의 pixel layer 수 하한: nPixWMea > 값.  예: 0
    MU_DXY_MAX    = 0.3;          // 뮤온의 |dxy| 상한 [cm]: |dxy| < 값.  예: 0.3
    MU_DZ_MAX     = 20;           // 뮤온의 |dz| 상한 [cm]: |dz| < 값.  예: 20
    MU_ACC        = "none";       // 뮤온 acceptance 모양: "none" = |eta| 만 (기존 Run2 스킴은 뒤 단계에서 건다), "run2" = 2018 J/psi trigger acceptance, "step" = 아래 네 값
    MU_ETA_MAX    = NONE;         // 뮤온의 |eta| 상한: |eta| < 값.  예: 2.4, NONE (쓰지 않음)
    MU_ETA_SPLIT  = 1.6;          // step 의 |eta| 경계 (MU_ACC = "step" 일 때만 쓴다).  예: 1.6
    MU_PT_MID     = 3.5;          // step: |eta| 가 경계보다 작은 뮤온의 pT 하한 [GeV].  예: 3.5, 3.0
    MU_PT_FWD     = 1.5;          // step: 그 밖의 (전방) 뮤온의 pT 하한 [GeV].  예: 1.5, 2.0
    ZVTX_MAX      = NONE;         // 사건의 |zVtx| 상한 [cm]: |zVtx| < 값.  예: 15, NONE (쓰지 않음)
    HIBIN         = NONE;         // centrality 범위: 하한 <= cBin < 상한 (cBin = 2 x %, Nominal 표).  예: {0, 180} (0-90 %), NONE (쓰지 않음)
    RUN_RANGE     = "HIDoubleMuonPD_: 0 327122";   // 데이터의 run 범위.  "글자: 처음 끝" = 입력 파일 이름에 그 글자가 있으면 그 범위만 (DoubleMuon PD 는 327122 까지: PsiPeri PD 와 겹치지 않게).  예: {326381, 327564} (모든 파일에 같은 범위)
    EVT_TRIG_BITS = {12};         // 사건의 HLT bit (HLTriggers): 12 = HLT_HIL3Mu0NHitQ10_L2Mu0_MAXdR3p5_M1to5 (2018 J/psi trigger).  예: {12}
    QQ_TRIG_BITS  = {12};         // dimuon 의 trigger 짝 bit (Reco_QQ_trig): 12 = 위와 같은 path.  예: {12}
    MU_TRIG_BITS  = NONE;         // 두 뮤온 모두의 trigger 짝 bit (Reco_mu_trig).  예: {12}, NONE (쓰지 않음)
    GEN_MATCH     = true;         // MC 의 gen 짝: true = gen dimuon 과 짝지어진 후보만 (Reco_QQ_whichGen >= 0), false = 모두
    EXTRA_CUT     = NONE;         // 추가 조건 식 (pt1 = mu+, pt2 = mu-).  예: "pt >= 3 && max(pt1, pt2) > 3.5"
}

void Skim::Conditions::pp() {                  // ============ Run2 pp 2017 (SAMPLE 이 Run2_pp 로 시작할 때)
    MASS_DATA     = NONE;         // 데이터의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.0, 5.0}, NONE (창 없음: 기존 Run2 스킴과 같다)
    MASS_MC       = NONE;         // MC 의 질량 창 [GeV]: 하한 <= m < 상한.  예: {2.0, 5.0}, NONE (창 없음)
    SIGN          = "ALL";        // dimuon 부호: "ALL" = 모두 (recoQQsign 으로 구분), "OS" = 반대 부호만, "SS" = 같은 부호만
    QQ_PT         = NONE;         // dimuon pT 범위 [GeV]: 하한 <= pT < 상한.  예: {0, 50}, NONE (쓰지 않음)
    QQ_ABSY_MAX   = NONE;         // dimuon |y| 상한: |y| < 값.  예: 2.4, NONE (쓰지 않음)
    VTXPROB_MIN   = 0.01;         // dimuon vertex 확률 하한: VtxProb > 값.  예: 0.01
    MUON_MASK     = 10;           // 뮤온 종류: 10 = global + tracker, 8 = tracker, 2 = global
    MU_NTRK_MIN   = 5;            // 뮤온의 tracker layer 수 하한: nTrkWMea > 값.  예: 5
    MU_NPIX_MIN   = 0;            // 뮤온의 pixel layer 수 하한: nPixWMea > 값.  예: 0
    MU_DXY_MAX    = 0.3;          // 뮤온의 |dxy| 상한 [cm]: |dxy| < 값.  예: 0.3
    MU_DZ_MAX     = 20;           // 뮤온의 |dz| 상한 [cm]: |dz| < 값.  예: 20
    MU_ACC        = "none";       // 뮤온 acceptance 모양: "none" = |eta| 만 (기존 Run2 스킴은 뒤 단계에서 건다), "run2" = 2018 J/psi trigger acceptance, "step" = 아래 네 값
    MU_ETA_MAX    = NONE;         // 뮤온의 |eta| 상한: |eta| < 값.  예: 2.4, NONE (쓰지 않음)
    MU_ETA_SPLIT  = 1.6;          // step 의 |eta| 경계 (MU_ACC = "step" 일 때만 쓴다).  예: 1.6
    MU_PT_MID     = 3.5;          // step: |eta| 가 경계보다 작은 뮤온의 pT 하한 [GeV].  예: 3.5, 3.0
    MU_PT_FWD     = 1.5;          // step: 그 밖의 (전방) 뮤온의 pT 하한 [GeV].  예: 1.5, 2.0
    ZVTX_MAX      = NONE;         // 사건의 |zVtx| 상한 [cm]: |zVtx| < 값.  예: 15, NONE (쓰지 않음)
    HIBIN         = NONE;         // centrality 범위.  pp 에는 centrality 가 없어 NONE 으로 둔다
    RUN_RANGE     = NONE;         // 데이터의 run 범위 (처음과 끝 포함).  예: {306546, 306826}
    EVT_TRIG_BITS = {3};          // 사건의 HLT bit (HLTriggers): 3 = HLT_HIL1DoubleMu0 (2017 pp J/psi trigger).  예: {3}
    QQ_TRIG_BITS  = {3};          // dimuon 의 trigger 짝 bit (Reco_QQ_trig): 3 = 위와 같은 path.  예: {3}
    MU_TRIG_BITS  = NONE;         // 두 뮤온 모두의 trigger 짝 bit (Reco_mu_trig).  예: {3}, NONE (쓰지 않음)
    GEN_MATCH     = true;         // MC 의 gen 짝: true = gen dimuon 과 짝지어진 후보만 (Reco_QQ_whichGen >= 0), false = 모두
    EXTRA_CUT     = NONE;         // 추가 조건 식 (pt1 = mu+, pt2 = mu-).  예: "pt >= 3 && max(pt1, pt2) > 3.5"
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
#include "TNamed.h"
#include "TStopwatch.h"
#include "TTree.h"

#include "include/skim_cuts.hxx"
#include "include/centrality.hxx"
#include "include/onia_run2.hxx"

namespace {
struct LumiCountRun2 { Long64_t nEvents = 0, nPass = 0, nCand = 0; };
constexpr double kMassJpsi = 3.096, kMassPsi2S = 3.686;   // cutsAndBin.h 의 pdgMass 값 (ctau3D2S = ctau3D x 3.686/3.096)
}  // namespace

// 인자는 모두 선택이다. 비우면 맨 위 '수정하는 곳' 의 값을 쓴다 (첫 사건, 끝 사건의 -2 = 맨 위의 값).
int SkimRun2(std::string inputFiles = "", std::string outputFile = "", Long64_t firstEntry = -2, Long64_t lastEntry = -2,
             std::string cutFile = "") {
    using std::cout;
    using std::endl;
    TStopwatch timer;
    timer.Start();

    // ---------------------------------------------------------------- 할 일 정하기: 입력, 출력, 사건 범위, 조건
    //   run_skim.py 가 부르면 받은 인자 그대로, 손으로 돌리면 맨 위 '수정하는 곳' 의 값 (include/skim_job.hxx)
    Skim::HandSettings hand{SAMPLE, ::INPUT_FILES, OUT_DIR, ::OUTPUT_FILE, FIRST_EVENT, LAST_EVENT, PATHS_CONF, {}, {}};
    hand.pbpb.PbPb();          // 맨 위의 조건 묶음 두 개를 채운다
    hand.pp.pp();
    Skim::Job job;
    if (!Skim::prepareJob(job, "SkimRun2", inputFiles, outputFile, firstEntry, lastEntry, cutFile, hand)) return 1;
    Skim::Cuts& cuts = job.cuts;
    outputFile = job.output;
    Skim::ExtraCut extraCut;
    if (!extraCut.init(cuts.extraCut)) return 1;
    const bool isMC = cuts.isMC, isPbPb = cuts.isPbPb;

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
    cout << "[SkimRun2] input " << (job.byHand ? job.sample : inputFiles) << "  (" << chain.GetNtrees() << " files, " << nTotal << " events)" << endl;
    cout << "[SkimRun2] entries [" << firstEntry << ", " << lastEntry << ")  " << (isPbPb ? "PbPb" : "pp") << (isMC ? " MC" : " data")
         << "  cuts " << job.where << endl;

    static Run2::OniaTree in;           // 배열이 커서 static
    if (nTotal > 0) {
        chain.LoadTree(0);
        if (!Run2::formatOK(chain.GetTree())) {
            std::cerr << "[SkimRun2] 읽을 수 없는 형식이다 (Reco_QQ_size 가 Short_t 가 아니거나 Reco_QQ_mupl_idx 가 없다). GEN-only 파일은 스킴 대상이 아니다" << endl;
            return 1;
        }
        if (!in.setTree(&chain, isMC)) { std::cerr << "[SkimRun2] 필요한 branch 가 없다" << endl; return 1; }
        if (isPbPb && !isMC && !in.hasHF) { std::cerr << "[SkimRun2] SumET_HF branch 가 없다: centrality 를 계산할 수 없다" << endl; return 1; }
        if (isPbPb && isMC && !in.hasCentrality) { std::cerr << "[SkimRun2] Centrality branch 가 없다" << endl; return 1; }
    }

    // ---------------------------------------------------------------- 출력
    TFile* fout = TFile::Open(outputFile.c_str(), "recreate");
    if (!fout || fout->IsZombie()) { std::cerr << "[SkimRun2] 출력 파일을 만들 수 없다: " << outputFile << endl; return 1; }

    const int kMax = Run2::kMaxCand;
    int evt = 0, runN = 0, lumiN = 0, cBin = -1, cBinUp = -1, cBinDown = -1, nDimu = 0;
    float vz = 0;
    static float mass[kMax], pt[kMax], y[kMax], eta[kMax], pt1[kMax], pt2[kMax], eta1[kMax], eta2[kMax];
    static float ctau3D[kMax], ctau3DErr[kMax], ctau3DRes[kMax], ctau3D2S[kMax], ctau3DErr2S[kMax], ctau3DRes2S[kMax];
    static int recoQQsign[kMax];
    static double TnPweight[kMax];
    double weight = 1;

    TTree* tout = new TTree("mmepevt", "dimuons, one row per event");
    tout->SetMaxTreeSize(1000000000000LL);
    tout->Branch("event", &evt, "event/I");
    tout->Branch("runN", &runN, "runN/I");
    tout->Branch("lumi", &lumiN, "lumi/I");
    if (isPbPb) {
        tout->Branch("cBin", &cBin, "cBin/I");
        tout->Branch("cBinUp", &cBinUp, "cBinUp/I");
        tout->Branch("cBinDown", &cBinDown, "cBinDown/I");
    }
    tout->Branch("vz", &vz, "vz/F");
    tout->Branch("nDimu", &nDimu, "nDimu/I");
    tout->Branch("mass", mass, "mass[nDimu]/F");
    tout->Branch("y", y, "y[nDimu]/F");
    tout->Branch("pt", pt, "pt[nDimu]/F");
    tout->Branch("pt1", pt1, "pt1[nDimu]/F");
    tout->Branch("pt2", pt2, "pt2[nDimu]/F");
    tout->Branch("eta", eta, "eta[nDimu]/F");
    tout->Branch("eta1", eta1, "eta1[nDimu]/F");
    tout->Branch("eta2", eta2, "eta2[nDimu]/F");
    tout->Branch("recoQQsign", recoQQsign, "recoQQsign[nDimu]/I");
    tout->Branch("ctau3D", ctau3D, "ctau3D[nDimu]/F");
    tout->Branch("ctau3DErr", ctau3DErr, "ctau3DErr[nDimu]/F");
    tout->Branch("ctau3DRes", ctau3DRes, "ctau3DRes[nDimu]/F");
    tout->Branch("ctau3D2S", ctau3D2S, "ctau3D2S[nDimu]/F");
    tout->Branch("ctau3DErr2S", ctau3DErr2S, "ctau3DErr2S[nDimu]/F");
    tout->Branch("ctau3DRes2S", ctau3DRes2S, "ctau3DRes2S[nDimu]/F");
    tout->Branch("weight", &weight, "weight/D");
    tout->Branch("TnPweight", TnPweight, "TnPweight[nDimu]/D");

    TH1D* hCut = Skim::makeCutflow();
    TH1D* hHiBin = nullptr;
    TH1D* hHiBinDiff = nullptr;
    if (isPbPb) {
        hHiBin = new TH1D("hHiBin", "table cBin (events passing run, HLT, zVtx);cBin;events", 201, 0, 201);
        hHiBinDiff = new TH1D("hHiBinDiff", "table cBin - OniaTree Centrality;#Delta cBin;events", 41, -20.5, 20.5);
    }
    std::map<ULong64_t, LumiCountRun2> lumis;

    // ---------------------------------------------------------------- 사건 loop
    Skim::Cand cand;
    int treeNumber = -1;
    ULong64_t lastKey = 0;
    LumiCountRun2* lastLumi = nullptr;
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
            cuts.selectRunRange(chain.GetFile()->GetName());
            for (const char* name : {"Reco_QQ_size", "Reco_mu_size"}) {
                TLeaf* leaf = chain.GetTree()->GetLeaf(name);
                if (leaf && leaf->GetMaximum() > kMax) {
                    std::cerr << "[SkimRun2] " << name << " 의 최대값이 배열 크기 " << kMax << " 보다 크다 (include/onia_run2.hxx 의 kMaxCand)" << endl;
                    return 1;
                }
            }
        }
        hCut->Fill(Skim::kEvents);

        // 1) 사건 조건
        if (isPbPb && !isMC) {          // 데이터: SumET_HF 를 2018 표에 넣는다
            cBin = Cent2018::hiBin(in.SumET_HF, Cent2018::kNominal);
            cBinUp = Cent2018::hiBin(in.SumET_HF, Cent2018::kSysUp);
            cBinDown = Cent2018::hiBin(in.SumET_HF, Cent2018::kSysDown);
        } else if (isPbPb) {            // MC: OniaTree 의 Centrality (MC 용 표로 계산된 값) 를 그대로 쓴다
            cBin = cBinUp = cBinDown = in.Centrality;
        }
        LumiCountRun2* lumi = nullptr;
        if (!isMC) {
            const ULong64_t key = (ULong64_t(in.runNb) << 32) | in.LS;
            if (key != lastKey || !lastLumi) { lastLumi = &lumis[key]; lastKey = key; }
            lumi = lastLumi;
            ++lumi->nEvents;
        }
        const int evFail = Skim::firstFailedEvent(cuts, in.runNb, in.HLTriggers, in.zVtx, cBin);
        for (int s = Skim::kEvtRun; s <= Skim::kEvtHiBin && s != evFail; ++s) hCut->Fill(s);
        if (isPbPb && (evFail < 0 || evFail == Skim::kEvtHiBin)) {
            hHiBin->Fill(cBin);
            if (in.hasCentrality) hHiBinDiff->Fill(cBin - in.Centrality);
        }
        if (evFail >= 0) continue;
        if (lumi) ++lumi->nPass;

        evt = in.eventNb;
        runN = in.runNb;
        lumiN = in.LS;
        vz = in.zVtx;
        weight = 1.;
        if (isMC) weight = (isPbPb ? Cent2018::ncoll(in.Centrality) : 1.) * in.Gen_weight;

        // 2) 후보 조건
        nDimu = 0;
        for (int iQQ = 0; iQQ < in.Reco_QQ_size; ++iQQ) {
            const short ipl = in.Reco_QQ_mupl_idx[iQQ], imi = in.Reco_QQ_mumi_idx[iQQ];
            if (ipl < 0 || imi < 0 || ipl >= in.Reco_mu_size || imi >= in.Reco_mu_size) continue;
            const auto* qq = static_cast<TLorentzVector*>(in.Reco_QQ_4mom->At(iQQ));
            const auto* mupl = static_cast<TLorentzVector*>(in.Reco_mu_4mom->At(ipl));
            const auto* mumi = static_cast<TLorentzVector*>(in.Reco_mu_4mom->At(imi));

            cand.mass = qq->M();   cand.pt = qq->Pt();   cand.y = qq->Rapidity();
            cand.sign = in.Reco_QQ_sign[iQQ];
            cand.vtxProb = in.Reco_QQ_VtxProb[iQQ];
            cand.whichGen = (isMC && in.hasWhichGen) ? in.Reco_QQ_whichGen[iQQ] : -1;
            cand.qqTrig = in.Reco_QQ_trig[iQQ];
            cand.trig1 = in.Reco_mu_trig[ipl];              cand.trig2 = in.Reco_mu_trig[imi];
            cand.pt1 = mupl->Pt();    cand.eta1 = mupl->Eta();
            cand.pt2 = mumi->Pt();    cand.eta2 = mumi->Eta();
            cand.sel1 = in.Reco_mu_SelectionType[ipl];      cand.sel2 = in.Reco_mu_SelectionType[imi];
            cand.nTrk1 = in.Reco_mu_nTrkWMea[ipl];          cand.nTrk2 = in.Reco_mu_nTrkWMea[imi];
            cand.nPix1 = in.Reco_mu_nPixWMea[ipl];          cand.nPix2 = in.Reco_mu_nPixWMea[imi];
            cand.dxy1 = in.Reco_mu_dxy[ipl];                cand.dxy2 = in.Reco_mu_dxy[imi];
            cand.dz1 = in.Reco_mu_dz[ipl];                  cand.dz2 = in.Reco_mu_dz[imi];
            cand.ctau = in.Reco_QQ_ctau[iQQ];               cand.ctauErr = in.Reco_QQ_ctauErr[iQQ];
            cand.ctau3D = in.Reco_QQ_ctau3D[iQQ];           cand.ctauErr3D = in.Reco_QQ_ctauErr3D[iQQ];
            cand.zVtx = in.zVtx;                            cand.hiBin = cBin;

            const int fail = Skim::firstFailedCand(cuts, cand, extraCut);
            Skim::fillCandCutflow(hCut, fail);
            if (fail >= 0) continue;

            mass[nDimu] = cand.mass;   pt[nDimu] = cand.pt;   y[nDimu] = cand.y;   eta[nDimu] = qq->Eta();
            pt1[nDimu] = cand.pt1;     eta1[nDimu] = cand.eta1;
            pt2[nDimu] = cand.pt2;     eta2[nDimu] = cand.eta2;
            recoQQsign[nDimu] = cand.sign;
            ctau3D[nDimu] = in.Reco_QQ_ctau3D[iQQ];
            ctau3DErr[nDimu] = in.Reco_QQ_ctauErr3D[iQQ];
            ctau3DRes[nDimu] = in.Reco_QQ_ctau3D[iQQ] / in.Reco_QQ_ctauErr3D[iQQ];
            ctau3D2S[nDimu] = ctau3D[nDimu] * (kMassPsi2S / kMassJpsi);
            ctau3DErr2S[nDimu] = ctau3DErr[nDimu] * (kMassPsi2S / kMassJpsi);
            ctau3DRes2S[nDimu] = ctau3DRes[nDimu] * (kMassPsi2S / kMassJpsi);
            TnPweight[nDimu] = 1.;
            ++nDimu;
        }
        if (nDimu > 0) {
            tout->Fill();
            hCut->Fill(Skim::kEvtStored);
            if (lumi) lumi->nCand += nDimu;
        }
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
    cout << "[SkimRun2] done: " << Long64_t(hCut->GetBinContent(Skim::kEvents + 1)) << " events -> "
         << Long64_t(hCut->GetBinContent(Skim::kCandUnique + 1)) << " candidates in " << tout->GetEntries() << " events in " << outputFile
         << "  (" << int(timer.RealTime()) << " s)" << endl;
    fout->Close();
    return 0;   // root -q 는 이 값을 종료 코드로 쓴다
}
