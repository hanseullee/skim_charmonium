// =====================================================================================
// CheckSkim.C — 만든 스킴 파일을 읽어 확인용 숫자를 찍는다 (한 줄에 "CHK <이름> <값>").
//   root -l -b -q 'CheckSkim.C+("스킴.root")'                     # 조건은 스킴 파일 안의 기록 (skimConfig) 에서 읽는다
//   root -l -b -q 'CheckSkim.C+("../output/manual/OniaSkim_Run3_PbPb2023_Data_*.root")'     # * 를 쓰면 맞는 것 중 가장 새 파일
//   root -l -b -q 'CheckSkim.C+("스킴.root", "", "lumi.txt", "", 1, "그림.png", "제목")'      # (run, LS) 목록과 그림도
// 인자: 스킴, 조건 파일 (비우면 스킴 안의 기록), (run, LS) 목록을 쓸 파일, 비교할 기존 스킴, 중복 사건 찾기 1 / 0, 그림 파일, 그림 제목, 중복 목록을 쓸 파일
// =====================================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "TCanvas.h"
#include "TFile.h"
#include "TH1.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TKey.h"
#include "TLatex.h"
#include "TNamed.h"
#include "TROOT.h"
#include "TStyle.h"
#include "TSystem.h"
#include "TTree.h"

#include "include/skim_cuts.hxx"

namespace {

struct Range {
    double lo = std::numeric_limits<double>::max(), hi = -std::numeric_limits<double>::max();
    void add(double v) { if (v < lo) lo = v; if (v > hi) hi = v; }
    void print(const char* name) const { if (hi >= lo) printf("CHK range %s %.6g %.6g\n", name, lo, hi); }
};

template <class V>
bool bindIf(TTree* t, const char* name, V* address) {
    if (!t->GetBranch(name)) return false;
    t->SetBranchStatus(name, 1);
    t->SetBranchAddress(name, address);
    return true;
}

// 사건 열쇠 (run << 32 | LS, event) 목록에서 중복 수를 센다 (정렬해서 이웃끼리 비교).
// 중복이 있으면 어느 (run, LS) 에 몇 개인지 글 파일로 쓴다 ("run LS 중복사건수").
Long64_t countDuplicates(std::vector<std::pair<ULong64_t, ULong64_t>>& keys, const char* listFile) {
    std::sort(keys.begin(), keys.end());
    Long64_t n = 0;
    std::map<ULong64_t, Long64_t> perLumi;
    for (size_t i = 1; i < keys.size(); ++i) {
        if (keys[i] == keys[i - 1]) { ++n; ++perLumi[keys[i].first]; }
    }
    printf("CHK duplicate_events %lld\n", n);
    if (n > 0) {
        std::map<ULong64_t, int> runs;
        for (const auto& kv : perLumi) ++runs[kv.first >> 32];
        printf("CHK duplicate_where %zu %zu\n", runs.size(), perLumi.size());   // run 수, LS 수
        if (listFile && listFile[0]) {
            if (FILE* out = fopen(listFile, "w")) {
                fprintf(out, "# run LS number_of_duplicated_events (same run, LS, event stored twice)\n");
                for (const auto& kv : perLumi) fprintf(out, "%llu %llu %lld\n", kv.first >> 32, kv.first & 0xffffffffULL, kv.second);
                fclose(out);
            }
        }
    }
    return n;
}

// 확인 그림에 넣는 histogram (파일에 붙지 않게 SetDirectory(nullptr))
struct Plots {
    TH1D *massOS = nullptr, *massSS = nullptr, *massHighPt = nullptr, *pt = nullptr, *y = nullptr, *event = nullptr;
    TH2D* muon = nullptr;
    void book(const Skim::Cuts& c, bool hasHiBin) {
        const double lo = c.useMass ? c.massMin : 2.0, hi = c.useMass ? c.massMax : 5.0;
        const int nb = std::max(20, int((hi - lo) / 0.01 + 0.5));
        massOS = new TH1D("pMassOS", ";dimuon mass (GeV);candidates / 10 MeV", nb, lo, hi);
        massSS = new TH1D("pMassSS", "", nb, lo, hi);
        massHighPt = new TH1D("pMassHighPt", ";dimuon mass (GeV), p_{T} #geq 6.5 GeV;candidates / 10 MeV", nb, lo, hi);
        pt = new TH1D("pPt", ";dimuon p_{T} (GeV);candidates / 0.5 GeV", 100, 0, 50);
        y = new TH1D("pY", ";dimuon y;candidates / 0.1", 52, -2.6, 2.6);
        event = hasHiBin ? new TH1D("pEvent", ";hiBin;events with a stored candidate", 201, 0, 201)
                         : new TH1D("pEvent", ";z_{vtx} (cm);events with a stored candidate", 100, -25, 25);
        muon = new TH2D("pMuon", ";muon |#eta|;muon p_{T} (GeV)", 50, 0, 2.5, 80, 0, 8);
        for (TH1* h : {(TH1*)massOS, (TH1*)massSS, (TH1*)massHighPt, (TH1*)pt, (TH1*)y, (TH1*)event, (TH1*)muon}) h->SetDirectory(nullptr);
    }
    void fill(const Skim::Cand& d) {
        (d.sign == 0 ? massOS : massSS)->Fill(d.mass);
        if (d.sign == 0 && d.pt >= 6.5) massHighPt->Fill(d.mass);
        if (d.sign == 0) { pt->Fill(d.pt); y->Fill(d.y); }
        muon->Fill(std::fabs(d.eta1), d.pt1);
        muon->Fill(std::fabs(d.eta2), d.pt2);
    }
    void save(const char* file, const char* title) {
        if (!file || !file[0] || !massOS) return;
        gROOT->SetBatch(kTRUE);
        gStyle->SetOptStat(0);
        TCanvas c("cCheck", "skim check", 1500, 900);
        c.Divide(3, 2, 0.004, 0.004);
        auto pad = [&](int i) { c.cd(i); gPad->SetLeftMargin(0.14); gPad->SetRightMargin(i == 6 ? 0.13 : 0.04); gPad->SetTopMargin(0.08); gPad->SetBottomMargin(0.13); };
        pad(1);
        massOS->SetLineColor(kBlack); massOS->SetMinimum(0); massOS->Draw("hist");
        if (massSS->GetEntries() > 0) { massSS->SetLineColor(kRed + 1); massSS->Draw("hist same"); }
        TLatex text; text.SetNDC(); text.SetTextSize(0.045);
        text.DrawLatex(0.30, 0.94, title);
        text.SetTextSize(0.04);
        text.DrawLatex(0.62, 0.85, massSS->GetEntries() > 0 ? "black: OS,  red: SS" : "opposite sign");
        pad(2); massHighPt->SetLineColor(kBlue + 1); massHighPt->SetMinimum(0); massHighPt->Draw("hist");
        pad(3); gPad->SetLogy(); pt->SetLineColor(kBlack); pt->Draw("hist");
        pad(4); y->SetLineColor(kBlack); y->SetMinimum(0); y->Draw("hist");
        pad(5); event->SetLineColor(kBlack); event->SetMinimum(0); event->Draw("hist");
        pad(6); gPad->SetLogz(); muon->Draw("colz");
        c.SaveAs(file);
    }
};

struct Counters {
    Plots plots;
    Long64_t rows = 0, cands = 0, groups = 0, nOS = 0, nSS = 0, nanMass = 0, nanCtau = 0, nanCtauErr = 0, evtViol[Skim::kNSteps] = {0}, candViol[Skim::kNSteps] = {0};
    Range mass, pt, absY, muPtMid, muPtFwd, muAbsEta, vtxProb, hiBin, absZ, run;
    void cand(const Skim::Cuts& c, const Skim::Cand& d, const Skim::ExtraCut& extra, bool haveVtx) {
        ++cands;
        (d.sign == 0 ? nOS : nSS)++;
        mass.add(d.mass); pt.add(d.pt); absY.add(std::fabs(d.y));
        for (int k = 0; k < 2; ++k) {
            const double eta = std::fabs(k ? d.eta2 : d.eta1), p = k ? d.pt2 : d.pt1;
            muAbsEta.add(eta);
            (eta < c.muEtaSplit ? muPtMid : muPtFwd).add(p);
        }
        if (haveVtx) vtxProb.add(d.vtxProb);
        if (!std::isfinite(d.mass)) ++nanMass;
        if (plots.massOS) plots.fill(d);
        const int fail = Skim::firstFailedCand(c, d, extra);
        if (fail >= 0) ++candViol[fail];
    }
    void print(const Skim::Cuts& c) const {
        printf("CHK rows %lld\nCHK candidates %lld\nCHK events_with_cand %lld\nCHK n_os %lld\nCHK n_ss %lld\n", rows, cands, groups, nOS, nSS);
        printf("CHK nan mass %lld\nCHK nan ctau %lld\nCHK nan ctauErr %lld\n", nanMass, nanCtau, nanCtauErr);
        for (int s = Skim::kEvtRun; s <= Skim::kEvtHiBin; ++s) printf("CHK violation %d|%s|%lld\n", s, Skim::kStepLabels[s], evtViol[s]);
        for (int s = Skim::kCandGen; s < Skim::kNSteps; ++s) printf("CHK violation %d|%s|%lld\n", s, Skim::kStepLabels[s], candViol[s]);
        mass.print("mass"); pt.print("pt"); absY.print("absY"); muPtMid.print("muPtMid"); muPtFwd.print("muPtFwd"); muAbsEta.print("muAbsEta");
        vtxProb.print("vtxProb"); hiBin.print("hiBin"); absZ.print("absZ"); run.print("run");
        printf("CHK mu_eta_split %g\n", c.muEtaSplit);
    }
};

// ---------------------------------------------------------------- skimOnia (Run3, 후보 하나가 한 줄)
void checkFlat(TTree* t, const Skim::Cuts& cuts, Skim::ExtraCut& extra, bool doDuplicates, const char* plotFile, const char* title, const char* dupFile) {
    UInt_t run = 0, ls = 0, event = 0;
    Float_t zVtx = 0, m = 0, pt = 0, y = 0, vtxProb = 0, ctau = 0, ctauErr = 0, ctau3D = 0, ctauErr3D = 0;
    Float_t pt1 = 0, pt2 = 0, eta1 = 0, eta2 = 0, dxy1 = 0, dxy2 = 0, dz1 = 0, dz2 = 0;
    ULong64_t hlt = 0;
    unsigned long qqTrig = 0, trig1 = 0, trig2 = 0;
    Short_t sign = 0, whichGen = -1;
    Int_t sel1 = 0, sel2 = 0, nTrk1 = 0, nTrk2 = 0, nPix1 = 0, nPix2 = 0, hiBin = -1;
    t->SetBranchStatus("*", 0);
    const bool hasRun = bindIf(t, "runNb", &run) && bindIf(t, "LS", &ls) && bindIf(t, "eventNb", &event);
    bindIf(t, "zVtx", &zVtx);
    const bool hasHLT = bindIf(t, "HLTriggers", &hlt);
    bindIf(t, "Reco_QQ_4mom_m", &m); bindIf(t, "Reco_QQ_4mom_pt", &pt); bindIf(t, "Reco_QQ_4mom_y", &y);
    bindIf(t, "Reco_QQ_sign", &sign); bindIf(t, "Reco_QQ_VtxProb", &vtxProb); bindIf(t, "Reco_QQ_trig", &qqTrig);
    bindIf(t, "Reco_QQ_ctau", &ctau); bindIf(t, "Reco_QQ_ctauErr", &ctauErr);
    const bool has3D = bindIf(t, "Reco_QQ_ctau3D", &ctau3D) && bindIf(t, "Reco_QQ_ctauErr3D", &ctauErr3D);
    bindIf(t, "Reco_mu_trig_mupl", &trig1); bindIf(t, "Reco_mu_trig_mumi", &trig2);
    bindIf(t, "Reco_mu_SelectionType_mupl", &sel1); bindIf(t, "Reco_mu_SelectionType_mumi", &sel2);
    bindIf(t, "Reco_mu_4mom_pt_mupl", &pt1); bindIf(t, "Reco_mu_4mom_pt_mumi", &pt2);
    bindIf(t, "Reco_mu_4mom_eta_mupl", &eta1); bindIf(t, "Reco_mu_4mom_eta_mumi", &eta2);
    bindIf(t, "Reco_mu_nTrkWMea_mupl", &nTrk1); bindIf(t, "Reco_mu_nTrkWMea_mumi", &nTrk2);
    bindIf(t, "Reco_mu_nPixWMea_mupl", &nPix1); bindIf(t, "Reco_mu_nPixWMea_mumi", &nPix2);
    bindIf(t, "Reco_mu_dxy_mupl", &dxy1); bindIf(t, "Reco_mu_dxy_mumi", &dxy2);
    bindIf(t, "Reco_mu_dz_mupl", &dz1); bindIf(t, "Reco_mu_dz_mumi", &dz2);
    const bool hasHiBin = bindIf(t, "hiBin", &hiBin);
    const bool hasGen = bindIf(t, "Reco_QQ_whichGen", &whichGen);

    Skim::Cuts c = cuts;
    if (!hasHLT) c.evtTrigMask = 0;
    if (!hasHiBin) c.useHiBin = false;
    if (!hasGen) c.genMatch = false;
    const bool extraUses3D = cuts.extraCut.find("3D") != std::string::npos;
    Skim::ExtraCut noExtra;
    const Skim::ExtraCut& useExtra = (extraUses3D && !has3D) ? noExtra : extra;
    if (extraUses3D && !has3D) printf("CHK note EXTRA_CUT 은 ctau3D 를 쓰는데 slim 파일에는 그 branch 가 없어 다시 적용하지 않았다\n");

    Counters n;
    n.plots.book(c, hasHiBin);
    std::vector<std::pair<ULong64_t, ULong64_t>> keys;
    ULong64_t lastA = ~0ULL, lastB = ~0ULL;
    Skim::Cand d;
    const Long64_t N = t->GetEntries();
    for (Long64_t i = 0; i < N; ++i) {
        t->GetEntry(i);
        ++n.rows;
        const ULong64_t a = (ULong64_t(run) << 32) | ls, b = event;
        if (a != lastA || b != lastB) {            // 새 사건
            ++n.groups;
            lastA = a; lastB = b;
            if (doDuplicates && hasRun) keys.emplace_back(a, b);
            n.plots.event->Fill(hasHiBin ? hiBin : zVtx);
        }
        n.absZ.add(std::fabs(zVtx));
        if (hasRun) n.run.add(run);
        if (hasHiBin) n.hiBin.add(hiBin);
        const int evFail = Skim::firstFailedEvent(c, run, hlt, zVtx, hiBin);
        if (evFail >= 0) ++n.evtViol[evFail];
        d.mass = m; d.pt = pt; d.y = y; d.sign = sign; d.vtxProb = vtxProb; d.whichGen = whichGen;
        d.qqTrig = qqTrig; d.trig1 = trig1; d.trig2 = trig2;
        d.pt1 = pt1; d.eta1 = eta1; d.pt2 = pt2; d.eta2 = eta2;
        d.sel1 = sel1; d.sel2 = sel2; d.nTrk1 = nTrk1; d.nTrk2 = nTrk2; d.nPix1 = nPix1; d.nPix2 = nPix2;
        d.dxy1 = dxy1; d.dxy2 = dxy2; d.dz1 = dz1; d.dz2 = dz2;
        d.ctau = ctau; d.ctauErr = ctauErr; d.ctau3D = ctau3D; d.ctauErr3D = ctauErr3D; d.zVtx = zVtx; d.hiBin = hiBin;
        n.cand(c, d, useExtra, true);
        if (!std::isfinite(ctau)) ++n.nanCtau;
        if (!std::isfinite(ctauErr)) ++n.nanCtauErr;
    }
    n.print(c);
    if (doDuplicates && hasRun) countDuplicates(keys, dupFile);
    n.plots.save(plotFile, title);
}

// ---------------------------------------------------------------- mmepevt (Run2, 사건 하나가 한 줄)
void checkEventTree(TTree* t, const Skim::Cuts& cuts, Skim::ExtraCut& extra, bool doDuplicates, const char* plotFile, const char* title, const char* dupFile) {
    const int kMax = 1000;
    Int_t event = 0, run = 0, ls = 0, cBin = -1, nDimu = 0;
    Float_t vz = 0;
    static Float_t m[kMax], pt[kMax], y[kMax], pt1[kMax], pt2[kMax], eta1[kMax], eta2[kMax], ct[kMax], cte[kMax];
    static Int_t sign[kMax];
    t->SetBranchStatus("*", 0);
    bindIf(t, "event", &event); bindIf(t, "runN", &run); bindIf(t, "lumi", &ls);
    const bool hasC = bindIf(t, "cBin", &cBin);
    bindIf(t, "vz", &vz); bindIf(t, "nDimu", &nDimu);
    bindIf(t, "mass", m); bindIf(t, "pt", pt); bindIf(t, "y", y); bindIf(t, "pt1", pt1); bindIf(t, "pt2", pt2);
    bindIf(t, "eta1", eta1); bindIf(t, "eta2", eta2); bindIf(t, "recoQQsign", sign); bindIf(t, "ctau3D", ct); bindIf(t, "ctau3DErr", cte);

    // mmepevt 에 없는 값의 조건은 끈다
    Skim::Cuts c = cuts;
    c.evtTrigMask = 0; c.genMatch = false; c.vtxProbMin = -1; c.qqTrigMask = 0; c.muTrigMask = 0; c.muonMask = 0;
    c.nTrkMin = -1; c.nPixMin = -1; c.dxyMax = -1; c.dzMax = -1;
    if (!hasC) c.useHiBin = false;
    if (cuts.isMC) c.useRun = false;
    const bool extraOK = cuts.extraCut.find("vtxProb") == std::string::npos &&
                         std::regex_search(cuts.extraCut, std::regex("\\bctau(Err)?\\b")) == false;
    Skim::ExtraCut noExtra;
    const Skim::ExtraCut& useExtra = extraOK ? extra : noExtra;
    if (!extraOK) printf("CHK note EXTRA_CUT 은 mmepevt 에 없는 값 (vtxProb, ctau, ctauErr) 을 써서 다시 적용하지 않았다\n");

    Counters n;
    n.plots.book(c, hasC);
    std::vector<std::pair<ULong64_t, ULong64_t>> keys;
    Skim::Cand d;
    const Long64_t N = t->GetEntries();
    for (Long64_t i = 0; i < N; ++i) {
        t->GetEntry(i);
        ++n.rows;
        ++n.groups;
        n.plots.event->Fill(hasC ? cBin : vz);
        if (doDuplicates && !cuts.isMC) keys.emplace_back((ULong64_t(UInt_t(run)) << 32) | UInt_t(ls), ULong64_t(UInt_t(event)));
        n.absZ.add(std::fabs(vz));
        if (!cuts.isMC) n.run.add(run);
        if (hasC) n.hiBin.add(cBin);
        const int evFail = Skim::firstFailedEvent(c, run, 0, vz, cBin);
        if (evFail >= 0) ++n.evtViol[evFail];
        for (int j = 0; j < nDimu; ++j) {
            d = Skim::Cand();
            d.mass = m[j]; d.pt = pt[j]; d.y = y[j]; d.sign = sign[j];
            d.pt1 = pt1[j]; d.eta1 = eta1[j]; d.pt2 = pt2[j]; d.eta2 = eta2[j];
            d.ctau3D = ct[j]; d.ctauErr3D = cte[j]; d.zVtx = vz; d.hiBin = cBin;
            n.cand(c, d, useExtra, false);
            if (!std::isfinite(ct[j])) ++n.nanCtau;
            if (!std::isfinite(cte[j])) ++n.nanCtauErr;
        }
    }
    n.print(c);
    if (doDuplicates && !cuts.isMC) countDuplicates(keys, dupFile);
    n.plots.save(plotFile, title);
}

void printTree(TFile* f, const char* name) {
    if (auto* t = dynamic_cast<TTree*>(f->Get(name)))
        printf("CHK tree %s %lld %d\n", name, t->GetEntries(), t->GetListOfBranches()->GetEntries());
}

}  // namespace

// 조건 파일을 주지 않았을 때: 스킴 파일 안의 기록 (skimConfig) 에서 조건을 읽는다.
// 기록에서 "# ---- 입력" 줄 뒤가 조건 묶음이다. 묶음이 여럿이면 (입력 파일마다 run 범위가 다른 표본) 첫 묶음을 쓰고 run 범위는 보지 않는다.
bool readStoredCuts(const char* skimFile, Skim::Cuts& cuts) {
    std::string text;
    if (TFile* f = TFile::Open(skimFile)) {
        if (auto* config = dynamic_cast<TNamed*>(f->Get("skimConfig"))) text = config->GetTitle();
        delete f;
    }
    const std::string marker = "# ---- 입력";
    std::vector<std::string> blocks;
    size_t at = text.find(marker);
    if (at == std::string::npos) blocks.push_back(text);
    while (at != std::string::npos) {
        const size_t lineEnd = text.find('\n', at);
        const size_t next = text.find(marker, at + 1);
        const size_t start = lineEnd == std::string::npos ? text.size() : lineEnd + 1;
        blocks.push_back(text.substr(start, (next == std::string::npos ? text.size() : next) - start));
        at = next;
    }
    if (blocks[0].find('=') == std::string::npos) {
        printf("CHK error 스킴 파일 안에 조건 기록 (skimConfig) 이 없다. 조건 파일을 둘째 인자로 준다\n");
        return false;
    }
    if (!cuts.readText(blocks[0])) return false;
    if (blocks.size() > 1) { cuts.useRun = false; cuts.runRules.clear(); }
    return true;
}

int CheckSkim(const char* skimPath, const char* cutFile = "", const char* lumiOut = "", const char* refFile = "", int checkDuplicates = 1,
              const char* plotFile = "", const char* plotTitle = "", const char* duplicateList = "") {
    TString found = skimPath;                      // 경로에 * 가 있으면 맞는 것 중 가장 새 파일을 본다
    if (found.Contains("*")) {
        found = gSystem->GetFromPipe(Form("ls -t %s 2>/dev/null | head -1", skimPath));
        if (found.IsNull()) { printf("CHK error 맞는 스킴 파일이 없다: %s\n", skimPath); return 1; }
        printf("CHK file %s\n", found.Data());
    }
    const char* skimFile = found.Data();
    Skim::Cuts cuts;
    if (cutFile && cutFile[0]) { if (!cuts.read(cutFile)) return 1; }
    else if (!readStoredCuts(skimFile, cuts)) return 1;
    Skim::ExtraCut extra;
    if (!extra.init(cuts.extraCut)) return 1;

    TFile* f = TFile::Open(skimFile);
    if (!f || f->IsZombie()) { printf("CHK error 스킴 파일을 열 수 없다\n"); return 1; }
    printf("CHK size_bytes %lld\n", f->GetSize());
    printf("CHK recovered %d\n", f->TestBit(TFile::kRecovered) ? 1 : 0);
    for (const char* name : {"skimOnia", "skimOniaGen", "mmepevt", "skimLumi"}) printTree(f, name);
    int nConfig = 0;
    for (auto* k : *f->GetListOfKeys()) if (std::string(k->GetName()) == "skimConfig") ++nConfig;
    printf("CHK n_skimConfig %d\n", nConfig);

    if (auto* h = dynamic_cast<TH1*>(f->Get("hCutflow"))) {
        for (int i = 1; i <= h->GetNbinsX(); ++i) printf("CHK cutflow %d|%s|%.0f\n", i - 1, h->GetXaxis()->GetBinLabel(i), h->GetBinContent(i));
    } else printf("CHK error hCutflow 가 없다\n");
    if (auto* h = dynamic_cast<TH1*>(f->Get("hHiBinDiff"))) {
        const double all = h->Integral(0, h->GetNbinsX() + 1), same = h->GetBinContent(h->FindBin(0.));
        const double near = h->Integral(h->FindBin(-1.), h->FindBin(1.));
        printf("CHK hibin_diff %.0f %.0f %.0f\n", all, same, near);   // 전체, 차이 0, 차이 +-1 이내
    }

    // 저장된 값 다시 확인
    if (auto* t = dynamic_cast<TTree*>(f->Get("skimOnia"))) checkFlat(t, cuts, extra, checkDuplicates != 0 && !cuts.isMC, plotFile, plotTitle, duplicateList);
    else if (auto* t2 = dynamic_cast<TTree*>(f->Get("mmepevt"))) checkEventTree(t2, cuts, extra, checkDuplicates != 0, plotFile, plotTitle, duplicateList);
    else printf("CHK error skimOnia 도 mmepevt 도 없다\n");

    // (run, LS) 목록
    if (auto* tl = dynamic_cast<TTree*>(f->Get("skimLumi"))) {
        UInt_t run = 0, ls = 0;
        Long64_t nEvents = 0, nPass = 0, nCand = 0;
        tl->SetBranchAddress("run", &run); tl->SetBranchAddress("ls", &ls);
        tl->SetBranchAddress("nEvents", &nEvents); tl->SetBranchAddress("nPass", &nPass); tl->SetBranchAddress("nCand", &nCand);
        std::map<std::pair<UInt_t, UInt_t>, std::vector<Long64_t>> sum;
        Long64_t totE = 0, totP = 0, totC = 0;
        for (Long64_t i = 0; i < tl->GetEntries(); ++i) {
            tl->GetEntry(i);
            auto& v = sum[{run, ls}];
            if (v.empty()) v.assign(3, 0);
            v[0] += nEvents; v[1] += nPass; v[2] += nCand;
            totE += nEvents; totP += nPass; totC += nCand;
        }
        printf("CHK lumi_total %zu %lld %lld %lld\n", sum.size(), totE, totP, totC);
        if (lumiOut && lumiOut[0]) {
            FILE* out = fopen(lumiOut, "w");
            if (out) {
                for (const auto& kv : sum) fprintf(out, "%u %u %lld %lld %lld\n", kv.first.first, kv.first.second, kv.second[0], kv.second[1], kv.second[2]);
                fclose(out);
            }
        }
    }

    // 기존 스킴
    if (refFile && refFile[0]) {
        TFile* r = TFile::Open(refFile);
        if (r && !r->IsZombie()) {
            // 줄 수와, 이 스킴과 같은 질량 창 안의 후보 수 (기존 스킴의 질량 창이 더 넓을 수 있다)
            if (auto* t = dynamic_cast<TTree*>(r->Get("skimOnia"))) {
                printf("CHK ref skimOnia %lld %d\n", t->GetEntries(), t->GetListOfBranches()->GetEntries());
                if (auto* g = dynamic_cast<TTree*>(r->Get("skimOniaGen"))) printf("CHK ref skimOniaGen %lld %d\n", g->GetEntries(), g->GetListOfBranches()->GetEntries());
                if (cuts.useMass && t->GetBranch("Reco_QQ_4mom_m")) {
                    Float_t m = 0;
                    t->SetBranchStatus("*", 0); t->SetBranchStatus("Reco_QQ_4mom_m", 1); t->SetBranchAddress("Reco_QQ_4mom_m", &m);
                    Long64_t inWindow = 0;
                    for (Long64_t i = 0; i < t->GetEntries(); ++i) { t->GetEntry(i); if (m >= cuts.massMin && m < cuts.massMax) ++inWindow; }
                    printf("CHK ref in_mass_window %lld 0\n", inWindow);
                }
            } else if (auto* t2 = dynamic_cast<TTree*>(r->Get("mmepevt"))) {
                Int_t nDimu = 0;
                static Float_t m[1000];
                t2->SetBranchStatus("*", 0); t2->SetBranchStatus("nDimu", 1); t2->SetBranchAddress("nDimu", &nDimu);
                t2->SetBranchStatus("mass", 1); t2->SetBranchAddress("mass", m);
                Long64_t cands = 0, inWindow = 0;
                for (Long64_t i = 0; i < t2->GetEntries(); ++i) {
                    t2->GetEntry(i);
                    cands += nDimu;
                    if (cuts.useMass) for (int j = 0; j < nDimu; ++j) if (m[j] >= cuts.massMin && m[j] < cuts.massMax) ++inWindow;
                }
                printf("CHK ref mmepevt %lld %d\nCHK ref candidates %lld 0\n", t2->GetEntries(), t2->GetListOfBranches()->GetEntries(), cands);
                if (cuts.useMass) printf("CHK ref in_mass_window %lld 0\n", inWindow);
            } else printf("CHK note 기존 스킴에 skimOnia, mmepevt 트리가 없다\n");
        } else printf("CHK note 기존 스킴을 열 수 없다\n");
    }
    printf("CHK done 1\n");
    return 0;
}
