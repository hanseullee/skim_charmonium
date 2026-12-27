#ifndef SKIMED_FINAL_SKIM_CUTS_HXX
#define SKIMED_FINAL_SKIM_CUTS_HXX
// =====================================================================================
// 스킴 조건 (Skim::Cuts) 과, dimuon 후보 하나가 조건을 통과하는지 보는 함수.  SkimRun3.C, SkimRun2.C, CheckSkim.C 가 같이 쓴다.
// 조건은 글 (한 줄에 "이름 = 값") 로 받는다: run_skim.py 가 쓴 조건 파일, 또는 매크로 맨 위의 조건 묶음을 푼 것 (include/skim_job.hxx).
//
//   이름            값의 예          뜻 (none 이면 그 조건을 쓰지 않는다)
//   IS_MC           0 | 1            MC 표본인가
//   IS_PBPB         0 | 1            PbPb 인가 (centrality 를 계산한다)
//   RUN_RANGE       0 327122         runMin <= runNb <= runMax.   입력 파일마다 다르게: HIDoubleMuonPD_: 0 327122  (파일 이름에 그 글자가 있으면 그 범위)
//   EVT_TRIG_BITS   24 25 26         HLTriggers 에 적은 bit 중 하나라도 켜진 사건
//   ZVTX_MAX        15               |zVtx| < 값
//   HIBIN           0 180            hiBinMin <= hiBin < hiBinMax   (PbPb 만)
//   MASS            2.5 4.4          massMin <= m < massMax
//   SIGN            OS | SS | ALL    반대 부호 | 같은 부호 | 모두
//   QQ_PT           0 50             ptMin <= dimuon pT < ptMax
//   QQ_ABSY_MAX     2.4              |y| < 값
//   VTXPROB_MIN     0.01             Reco_QQ_VtxProb > 값
//   QQ_TRIG_BITS    1                Reco_QQ_trig 에 적은 bit 중 하나라도 켜진 후보
//   MU_TRIG_BITS    1                두 뮤온 모두 Reco_mu_trig 에 적은 bit 중 하나라도 켜짐
//   MUON_MASK       8                두 뮤온 모두 (Reco_mu_SelectionType & 값) == 값.  8 tracker, 2 global, 10 둘 다
//   MU_NTRK_MIN     5                Reco_mu_nTrkWMea > 값
//   MU_NPIX_MIN     0                Reco_mu_nPixWMea > 값
//   MU_DXY_MAX      0.3              |Reco_mu_dxy| < 값
//   MU_DZ_MAX       20               |Reco_mu_dz| < 값
//   MU_ACC          step             뮤온 acceptance 모양: none | step | lowpt | run2
//   MU_ETA_MAX      2.4              |eta| < 값 (모든 모양에 공통.  none 이면 eta 조건 없음)
//   MU_ETA_SPLIT    1.6              step: |eta| < 값 이면 pT > MU_PT_MID, 아니면 pT > MU_PT_FWD
//   MU_PT_MID       3.5
//   MU_PT_FWD       1.5
//   GEN_MATCH       0 | 1            MC: gen dimuon 과 짝지어진 후보만 (Reco_QQ_whichGen >= 0)
//   WRITE_GEN       0 | 1            MC (Run3): gen dimuon 트리 skimOniaGen 도 쓴다
//   BRANCHES        slim | full      Run3: 저장할 branch 묶음
//   POLARIZATION    0 | 1            Run3: cosHX, phiHX, cosCS, phiCS (+ event plane) 추가
//   EP_INDEX        -1               POLARIZATION 일 때: -1 이면 rpAng 전체, 0 이상이면 그 번호의 event plane 하나
//   EXTRA_CUT       pt >= 3 && pt1 > 2 && pt2 > 2      추가 조건 (아래 kExtraNames 의 이름으로 쓴 식)
// =====================================================================================

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <vector>
#include "TFormula.h"
#include "TH1D.h"
#include "Rtypes.h"

namespace Skim {

// ---------------------------------------------------------------- 글자 다루기
inline std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
inline std::string lower(std::string s) {
    for (auto& c : s) c = std::tolower(static_cast<unsigned char>(c));
    return s;
}
inline bool isNone(const std::string& v) { const auto l = lower(v); return l.empty() || l == "none"; }
inline std::vector<double> numbers(const std::string& v) {
    std::vector<double> out;
    std::stringstream ss(v);
    std::string w;
    while (ss >> w) out.push_back(std::atof(w.c_str()));
    return out;
}
// "24 25 26" -> bit 24, 25, 26 이 켜진 mask.  none -> 0
inline ULong64_t bitMask(const std::string& v) {
    if (isNone(v)) return 0;
    ULong64_t mask = 0;
    for (double b : numbers(v)) if (b >= 0 && b < 64) mask |= (1ULL << int(b));
    return mask;
}

// 값의 글을 한 가지 꼴로 고른다: [2.5, 4.4] -> 2.5 4.4,  None -> none,  True / False -> 1 / 0,  "OS" -> OS
// (run_skim.py 에 적는 꼴로 적어도 같은 뜻이 되게)
inline std::string normalValue(const std::string& key, const std::string& value) {
    std::string v = trim(value);
    if (key == "EXTRA_CUT") {                        // 식은 그대로 둔다. 끝의 쉼표와 양 끝의 따옴표만 뗀다
        if (!v.empty() && v.back() == ',') v = trim(v.substr(0, v.size() - 1));
        if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.back() == v.front()) v = trim(v.substr(1, v.size() - 2));
        return isNone(v) ? "none" : v;
    }
    for (auto& c : v) if (c == '[' || c == ']' || c == ',' || c == '"' || c == '\'' || c == '(' || c == ')' || c == '{' || c == '}') c = ' ';
    std::stringstream ss(v);
    std::string word, out;
    while (ss >> word) {
        const auto l = lower(word);
        out += (out.empty() ? "" : " ") + (l == "true" ? std::string("1") : l == "false" ? std::string("0") : l == "none" ? std::string("none") : word);
    }
    return out.empty() ? "none" : out;
}

// ---------------------------------------------------------------- 조건 한 묶음
struct RunRule { std::string pattern; Long64_t lo, hi; };    // 입력 파일 이름에 pattern 이 있으면 lo <= run <= hi

struct Cuts {
    bool isMC = false, isPbPb = false;
    // 사건
    bool useRun = false;   Long64_t runMin = 0, runMax = 0;
    std::vector<RunRule> runRules;             // RUN_RANGE 가 입력 파일마다 다를 때 (selectRunRange 가 고른다)
    ULong64_t evtTrigMask = 0;
    double zVtxMax = -1;                       // < 0 : 쓰지 않음
    bool useHiBin = false; int hiBinMin = 0, hiBinMax = 200;
    // dimuon
    bool useMass = false;  double massMin = 0, massMax = 0;
    int sign = 0;                              // 0 OS, 1 SS, -1 모두
    bool usePt = false;    double ptMin = 0, ptMax = 0;
    double absYMax = -1;                       // < 0 : 쓰지 않음
    double vtxProbMin = -1;                    // < 0 : 쓰지 않음
    ULong64_t qqTrigMask = 0, muTrigMask = 0;
    // 뮤온
    int muonMask = 0;
    int nTrkMin = -1, nPixMin = -1;
    double dxyMax = -1, dzMax = -1;            // < 0 : 쓰지 않음
    int accType = 0;                           // 0 none, 1 step, 2 lowpt, 3 run2
    double muEtaMax = -1, muEtaSplit = 1.6, muPtMid = 3.5, muPtFwd = 1.5;   // muEtaMax < 0 : 쓰지 않음
    // MC, 출력
    bool genMatch = false, writeGen = true;
    bool slim = false, polarization = false;
    int epIndex = -1;
    std::string extraCut;
    std::string text;                          // 조건 파일 내용 그대로 (출력 파일의 skimConfig 에 적는다)

    // 조건 파일 한 줄 ("이름 = 값") 을 넣는다. 모르는 이름이면 false.
    bool set(const std::string& key, const std::string& rawValue) {
        const std::string value = normalValue(key, rawValue);
        const auto v = numbers(value);
        const bool none = isNone(value);
        if (key == "IS_MC") isMC = !none && v[0] != 0;
        else if (key == "IS_PBPB") isPbPb = !none && v[0] != 0;
        else if (key == "RUN_RANGE") {
            runRules.clear();
            useRun = false;
            if (value.find(':') != std::string::npos) {            // "글자: 처음 끝" (여럿이면 ; 로 나눈다): 입력 파일 이름에 따라 다른 범위
                std::stringstream rules(value);
                std::string rule;
                while (std::getline(rules, rule, ';')) {
                    const auto colon = rule.find(':');
                    if (colon == std::string::npos) return false;
                    const auto range = numbers(rule.substr(colon + 1));
                    if (range.size() != 2 || trim(rule.substr(0, colon)).empty()) return false;
                    runRules.push_back({trim(rule.substr(0, colon)), Long64_t(range[0]), Long64_t(range[1])});
                }
            } else {
                useRun = !none && v.size() == 2;
                if (useRun) { runMin = Long64_t(v[0]); runMax = Long64_t(v[1]); }
            }
        }
        else if (key == "EVT_TRIG_BITS") evtTrigMask = bitMask(value);
        else if (key == "ZVTX_MAX") zVtxMax = none ? -1 : v[0];
        else if (key == "HIBIN") { useHiBin = !none && v.size() == 2; if (useHiBin) { hiBinMin = int(v[0]); hiBinMax = int(v[1]); } }
        else if (key == "MASS") { useMass = !none && v.size() == 2; if (useMass) { massMin = v[0]; massMax = v[1]; } }
        else if (key == "SIGN") { const auto l = lower(value); sign = (l == "os") ? 0 : (l == "ss") ? 1 : -1; if (l != "os" && l != "ss" && l != "all") return false; }
        else if (key == "QQ_PT") { usePt = !none && v.size() == 2; if (usePt) { ptMin = v[0]; ptMax = v[1]; } }
        else if (key == "QQ_ABSY_MAX") absYMax = none ? -1 : v[0];
        else if (key == "VTXPROB_MIN") vtxProbMin = none ? -1 : v[0];
        else if (key == "QQ_TRIG_BITS") qqTrigMask = bitMask(value);
        else if (key == "MU_TRIG_BITS") muTrigMask = bitMask(value);
        else if (key == "MUON_MASK") muonMask = none ? 0 : int(v[0]);
        else if (key == "MU_NTRK_MIN") nTrkMin = none ? -1 : int(v[0]);
        else if (key == "MU_NPIX_MIN") nPixMin = none ? -1 : int(v[0]);
        else if (key == "MU_DXY_MAX") dxyMax = none ? -1 : v[0];
        else if (key == "MU_DZ_MAX") dzMax = none ? -1 : v[0];
        else if (key == "MU_ACC") {
            const auto l = lower(value);
            if (l == "none") accType = 0; else if (l == "step") accType = 1; else if (l == "lowpt") accType = 2; else if (l == "run2") accType = 3; else return false;
        }
        else if (key == "MU_ETA_MAX") muEtaMax = none ? -1 : v[0];
        else if (key == "MU_ETA_SPLIT") muEtaSplit = v.empty() ? 1.6 : v[0];
        else if (key == "MU_PT_MID") muPtMid = v.empty() ? 0 : v[0];
        else if (key == "MU_PT_FWD") muPtFwd = v.empty() ? 0 : v[0];
        else if (key == "GEN_MATCH") genMatch = !none && v[0] != 0;
        else if (key == "WRITE_GEN") writeGen = !none && v[0] != 0;
        else if (key == "BRANCHES") { const auto l = lower(value); if (l != "slim" && l != "full") return false; slim = (l == "slim"); }
        else if (key == "POLARIZATION") polarization = !none && v[0] != 0;
        else if (key == "EP_INDEX") epIndex = v.empty() ? -1 : int(v[0]);
        else if (key == "EXTRA_CUT") extraCut = none ? "" : value;
        else return false;
        return true;
    }

    // RUN_RANGE 가 입력 파일마다 다를 때: 지금 읽는 파일에 맞는 범위를 고른다 (맞는 글자가 없으면 범위 없음)
    void selectRunRange(const std::string& fileName) {
        if (runRules.empty()) return;
        useRun = false;
        const std::string base = fileName.substr(fileName.find_last_of('/') + 1);
        for (const auto& rule : runRules) {
            if (base.find(rule.pattern) != std::string::npos) { useRun = true; runMin = rule.lo; runMax = rule.hi; break; }
        }
    }

    // 조건 파일을 읽는다. 실패하면 false (모르는 이름, 파일 없음).
    bool read(const std::string& path) {
        std::ifstream in(path);
        if (!in) { std::cerr << "[cuts] 조건 파일을 열 수 없다: " << path << std::endl; return false; }
        return readLines(in);
    }
    // 글 (조건 파일의 내용과 같은 꼴) 에서 읽는다.
    bool readText(const std::string& content) {
        std::istringstream in(content);
        return readLines(in);
    }
    bool readLines(std::istream& in) {
        std::string line;
        while (std::getline(in, line)) {
            text += line + "\n";
            const auto body = trim(line.substr(0, line.find('#')));
            if (body.empty()) continue;
            const auto eq = body.find('=');
            if (eq == std::string::npos) { std::cerr << "[cuts] '이름 = 값' 이 아닌 줄: " << line << std::endl; return false; }
            const auto key = trim(body.substr(0, eq)), value = trim(body.substr(eq + 1));
            if (!set(key, value)) { std::cerr << "[cuts] 모르는 조건 또는 값: " << line << std::endl; return false; }
        }
        return true;
    }
};

// ---------------------------------------------------------------- 후보 하나의 값 (두 매크로가 채운다)
struct Cand {
    double mass = 0, pt = 0, y = 0;
    int sign = 0, whichGen = -1;
    double vtxProb = 0;
    ULong64_t qqTrig = 0, trig1 = 0, trig2 = 0;
    double pt1 = 0, eta1 = 0, pt2 = 0, eta2 = 0;            // 1 = mu+, 2 = mu-
    int sel1 = 0, sel2 = 0, nTrk1 = 0, nTrk2 = 0, nPix1 = 0, nPix2 = 0;
    double dxy1 = 0, dxy2 = 0, dz1 = 0, dz2 = 0;
    double ctau = 0, ctauErr = 0, ctau3D = 0, ctauErr3D = 0; // EXTRA_CUT 에서만 쓴다
    double zVtx = 0;
    int hiBin = -1;
};

// ---------------------------------------------------------------- 뮤온 acceptance
// lowpt: PsiROO 의 저 pT 지도 (pp 2024 기존 스킴). 꺾이는 점 (|eta|, pT) = (1.0, 3.3) (1.3, 2.1) | (1.3, 1.53) (1.7, 1.0)
inline double lowPtMapThreshold(double absEta) {
    if (absEta < 1.0) return 3.3;
    if (absEta < 1.3) return 3.3 + (2.1 - 3.3) / (1.3 - 1.0) * (absEta - 1.0);
    if (absEta < 1.7) return 1.53 + (1.0 - 1.53) / (1.7 - 1.3) * (absEta - 1.3);
    return 1.0;
}
// run2: 2018 PbPb J/psi trigger acceptance (cutsAndBin.h 의 IsAcceptanceQQ)
inline bool run2Acceptance(double pt, double absEta) {
    return (absEta < 1.2 && pt >= 3.5) || (absEta >= 1.2 && absEta < 2.1 && pt >= 5.47 - 1.89 * absEta) ||
           (absEta >= 2.1 && absEta < 2.4 && pt >= 1.5);
}
inline bool passMuonAcceptance(const Cuts& c, double eta, double pt) {
    const double a = std::fabs(eta);
    if (c.muEtaMax >= 0 && !(a < c.muEtaMax)) return false;
    if (c.accType == 1) return pt > (a < c.muEtaSplit ? c.muPtMid : c.muPtFwd);
    if (c.accType == 2) return pt >= lowPtMapThreshold(a);
    if (c.accType == 3) return run2Acceptance(pt, a);
    return true;
}

// ---------------------------------------------------------------- 추가 조건 (EXTRA_CUT)
// 식에 쓸 수 있는 이름.  pt1, eta1 = mu+,  pt2, eta2 = mu-.  hiBin 은 PbPb 만 뜻이 있다.
static const char* const kExtraNames[] = {"mass", "pt", "y", "pt1", "eta1", "pt2", "eta2", "vtxProb",
                                          "ctau", "ctauErr", "ctau3D", "ctauErr3D", "zVtx", "hiBin"};
constexpr int kNExtra = sizeof(kExtraNames) / sizeof(kExtraNames[0]);

struct ExtraCut {
    std::unique_ptr<TFormula> formula;
    // 이름을 TFormula 의 매개변수 [0], [1], ... 로 바꿔 한 번 컴파일한다. 식이 틀리면 false.
    bool init(const std::string& expr) {
        if (expr.empty()) return true;
        std::string e = expr;
        for (int i = 0; i < kNExtra; ++i)
            e = std::regex_replace(e, std::regex(std::string("\\b") + kExtraNames[i] + "\\b"), "[" + std::to_string(i) + "]");
        formula.reset(new TFormula("skimExtraCut", e.c_str()));
        if (formula->IsValid()) return true;
        std::cerr << "[cuts] EXTRA_CUT 을 읽을 수 없다: " << expr << "\n       쓸 수 있는 이름:";
        for (const char* n : kExtraNames) std::cerr << " " << n;
        std::cerr << std::endl;
        return false;
    }
    bool pass(const Cand& c) const {
        if (!formula) return true;
        const double p[kNExtra] = {c.mass, c.pt, c.y, c.pt1, c.eta1, c.pt2, c.eta2, c.vtxProb,
                                   c.ctau, c.ctauErr, c.ctau3D, c.ctauErr3D, c.zVtx, double(c.hiBin)};
        return formula->EvalPar(nullptr, p) != 0;
    }
};

// ---------------------------------------------------------------- cutflow
// hCutflow 의 칸. 앞 칸을 모두 통과한 것만 다음 칸에 센다.
enum Step {
    kEvents = 0, kEvtRun, kEvtTrig, kEvtZVtx, kEvtHiBin, kEvtStored,                     // 사건
    kCandAll, kCandGen, kCandMass, kCandSign, kCandKin, kCandVtx, kCandTrig,             // 후보
    kCandMuType, kCandMuQual, kCandMuAcc, kCandExtra,
    kCandUnique,        // 저장된 후보. DROP_DUPLICATES 로 중복 사건을 지우면 DropDuplicates.C 가 이 칸을 줄인다
    kNSteps
};
static const char* const kStepLabels[kNSteps] = {
    "events", "evt: run range", "evt: HLT bits", "evt: |zVtx|", "evt: hiBin", "evt: with stored cand",
    "cand: all", "cand: gen match", "cand: mass", "cand: sign", "cand: pT, |y|", "cand: VtxProb", "cand: trigger match",
    "cand: muon type", "cand: muon quality", "cand: muon acceptance", "cand: extra cut", "cand: stored (after duplicate removal)"};

inline TH1D* makeCutflow() {
    auto* h = new TH1D("hCutflow", "cutflow (each bin = passed all cuts up to this one)", kNSteps, 0, kNSteps);
    for (int i = 0; i < kNSteps; ++i) h->GetXaxis()->SetBinLabel(i + 1, kStepLabels[i]);
    return h;
}

// 사건 조건. 통과하지 못한 첫 단계 (kEvtRun ...) 를 돌려준다. 모두 통과하면 -1.
// hiBin 은 PbPb 일 때만 본다.
inline int firstFailedEvent(const Cuts& c, Long64_t run, ULong64_t hlt, double zVtx, int hiBin) {
    if (c.useRun && (run < c.runMin || run > c.runMax)) return kEvtRun;
    if (c.evtTrigMask && (hlt & c.evtTrigMask) == 0) return kEvtTrig;
    if (c.zVtxMax >= 0 && !(std::fabs(zVtx) < c.zVtxMax)) return kEvtZVtx;
    if (c.isPbPb && c.useHiBin && (hiBin < c.hiBinMin || hiBin >= c.hiBinMax)) return kEvtHiBin;
    return -1;
}

// 후보 조건. 통과하지 못한 첫 단계 (kCandGen ...) 를 돌려준다. 모두 통과하면 -1.
inline int firstFailedCand(const Cuts& c, const Cand& d, const ExtraCut& extra) {
    if (c.isMC && c.genMatch && d.whichGen < 0) return kCandGen;
    if (c.useMass && !(d.mass >= c.massMin && d.mass < c.massMax)) return kCandMass;
    if (c.sign == 0 && d.sign != 0) return kCandSign;
    if (c.sign == 1 && d.sign == 0) return kCandSign;
    if (c.usePt && !(d.pt >= c.ptMin && d.pt < c.ptMax)) return kCandKin;
    if (c.absYMax >= 0 && !(std::fabs(d.y) < c.absYMax)) return kCandKin;
    if (c.vtxProbMin >= 0 && !(d.vtxProb > c.vtxProbMin)) return kCandVtx;
    if (c.qqTrigMask && (d.qqTrig & c.qqTrigMask) == 0) return kCandTrig;
    if (c.muTrigMask && ((d.trig1 & c.muTrigMask) == 0 || (d.trig2 & c.muTrigMask) == 0)) return kCandTrig;
    if (c.muonMask && ((d.sel1 & c.muonMask) != c.muonMask || (d.sel2 & c.muonMask) != c.muonMask)) return kCandMuType;
    if (!(d.nTrk1 > c.nTrkMin && d.nTrk2 > c.nTrkMin && d.nPix1 > c.nPixMin && d.nPix2 > c.nPixMin)) return kCandMuQual;
    if (c.dxyMax >= 0 && !(std::fabs(d.dxy1) < c.dxyMax && std::fabs(d.dxy2) < c.dxyMax)) return kCandMuQual;
    if (c.dzMax >= 0 && !(std::fabs(d.dz1) < c.dzMax && std::fabs(d.dz2) < c.dzMax)) return kCandMuQual;
    if (!passMuonAcceptance(c, d.eta1, d.pt1) || !passMuonAcceptance(c, d.eta2, d.pt2)) return kCandMuAcc;
    if (!extra.pass(d)) return kCandExtra;
    return -1;
}

// 후보 하나를 cutflow 에 센다: kCandAll 부터 통과한 칸까지.
inline void fillCandCutflow(TH1D* h, int failed) {
    const int last = failed < 0 ? kNSteps : failed;
    for (int s = kCandAll; s < last; ++s) h->Fill(s);
}

}  // namespace Skim
#endif
