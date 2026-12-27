#ifndef SKIMED_FINAL_SKIM_JOB_HXX
#define SKIMED_FINAL_SKIM_JOB_HXX
// =====================================================================================
// 스킴 매크로 (SkimRun3.C, SkimRun2.C) 가 무엇을 읽어 어디에 쓸지를 정한다.
//   run_skim.py 가 부를 때 : 인자 (입력 파일, 출력 파일, 사건 범위, 조건 파일) 그대로
//   손으로 돌릴 때         : 매크로 맨 위 '수정하는 곳' 의 값.  입력은 config/paths.conf 에서 표본 이름으로 찾는다
// =====================================================================================
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <glob.h>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "TFile.h"
#include "TSystem.h"
#include "TTree.h"
#include "skim_cuts.hxx"

namespace Skim {

// ---------------------------------------------------------------- 매크로 맨 위 '수정하는 곳' 에 적는 값
struct NoneType {};

// 조건 하나의 값: NONE, 수 (2.4), 범위나 목록 ({2.5, 4.4}), 켬 / 끔 (true / false), 글 ("OS")
struct Value {
    std::string text = "none";
    Value() {}
    Value(NoneType) {}
    Value(bool on) : text(on ? "1" : "0") {}
    Value(int number) : text(std::to_string(number)) {}
    Value(double number) : text(format(number)) {}
    Value(const char* word) : text(word) {}
    Value(const std::string& word) : text(word) {}
    Value(std::initializer_list<double> numbers) {
        text.clear();
        for (double x : numbers) text += (text.empty() ? "" : " ") + format(x);
        if (text.empty()) text = "none";
    }
    static std::string format(double x) { char buffer[32]; snprintf(buffer, sizeof(buffer), "%g", x); return buffer; }
};

// 조건 한 묶음. 이름과 뜻은 run_skim.py 의 묶음 (RUN3_PB, RUN3_PP, RUN2_PB, RUN2_PP) 과 같다. 적지 않은 조건은 아래 기본값이다
struct Conditions {
    Value MASS_DATA, MASS_MC, SIGN = "OS", QQ_PT, QQ_ABSY_MAX, VTXPROB_MIN;
    Value MUON_MASK = 0, MU_NTRK_MIN, MU_NPIX_MIN, MU_DXY_MAX, MU_DZ_MAX;
    Value MU_ACC = "none", MU_ETA_MAX, MU_ETA_SPLIT = 1.6, MU_PT_MID = 3.5, MU_PT_FWD = 1.5;
    Value ZVTX_MAX, HIBIN, RUN_RANGE, EVT_TRIG_BITS, QQ_TRIG_BITS, MU_TRIG_BITS;
    Value GEN_MATCH = false, WRITE_GEN = false, BRANCHES_DATA = "full", POLARIZATION = false, EP_INDEX = -1, EXTRA_CUT;
    void PbPb();      // 값을 채우는 함수 둘. 매크로 맨 위 '수정하는 곳' 에서 정의한다 (그 안에서는 조건 이름만 적으면 된다)
    void pp();
};

// 손으로 돌릴 때 쓰는 값 한 벌 (매크로가 맨 위의 값으로 채운다)
struct HandSettings {
    std::string sample, inputFiles, outDir, outputFile;
    Long64_t firstEvent, lastEvent;
    std::string pathsConf;
    Conditions pbpb, pp;
};

// ---------------------------------------------------------------- 이번 실행이 할 일
struct Job {
    std::string sample;                  // 표본 이름 (손으로 돌릴 때)
    std::vector<std::string> files;      // 읽을 OniaTree (순서대로 이어 읽는다)
    std::vector<Long64_t> entries;       // 파일마다 사건 수 (손으로 돌릴 때만 미리 센다)
    std::string output;
    Long64_t first = 0, last = -1;       // 사건 범위 [first, last).  last < 0 = 끝까지
    Cuts cuts;
    bool byHand = false;
    std::string inputLines;              // 손으로 돌릴 때: 기록에 적을 입력 목록
    std::string where;                   // 조건을 어디서 얻었나
    Long64_t nInput = 0;                 // 입력 전체의 사건 수 (손으로 돌릴 때)

    // 스킴 파일 안의 skimConfig 에 적을 글. run_skim.py 가 쓰는 기록과 같은 꼴이라 확인 표가 그대로 읽는다.
    std::string configText(Long64_t nProcessed) const {
        if (!byHand) return cuts.text;
        char stamp[32];
        const std::time_t now = std::time(nullptr);
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", std::localtime(&now));
        std::ostringstream os;
        os << "# " << sample << "   만든 때 " << stamp << "   손으로 실행 (" << where << ")";
        if (nProcessed < nInput) os << "   TEST_EVENTS " << nProcessed;
        os << "\n# 입력 " << files.size() << " 파일, " << nInput << " 사건 (돌린 사건 " << nProcessed << ")\n" << inputLines << "\n";
        os << "# ---- 입력 " << files.size() << " 파일:";
        for (size_t i = 0; i < files.size() && i < 3; ++i) os << (i ? ", " : " ") << gSystem->BaseName(files[i].c_str());
        if (files.size() > 3) os << " ...";
        os << "\n" << cuts.text;
        return os.str();
    }
};

// ---------------------------------------------------------------- 글자 다루기
// 파일 이름 속 숫자를 수로 비교한다 (...Prime2 가 ...Prime10 앞). run_skim.py 와 같은 순서가 되게
inline bool naturalLess(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (std::isdigit(static_cast<unsigned char>(a[i])) && std::isdigit(static_cast<unsigned char>(b[j]))) {
            size_t i2 = i, j2 = j;
            while (i2 < a.size() && std::isdigit(static_cast<unsigned char>(a[i2]))) ++i2;
            while (j2 < b.size() && std::isdigit(static_cast<unsigned char>(b[j2]))) ++j2;
            const unsigned long long x = std::stoull(a.substr(i, i2 - i)), y = std::stoull(b.substr(j, j2 - j));
            if (x != y) return x < y;
            i = i2;
            j = j2;
        } else {
            if (a[i] != b[j]) return a[i] < b[j];
            ++i;
            ++j;
        }
    }
    return a.size() - i < b.size() - j;
}

inline std::vector<std::string> splitList(const std::string& text, char sep) {
    std::vector<std::string> out;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, sep)) if (!trim(item).empty()) out.push_back(trim(item));
    return out;
}

// 경로 (파일 이름이나 폴더 이름에 * 가능) 를 파일 목록으로. 자연 순서로 정렬한다
inline std::vector<std::string> expandPattern(const std::string& pattern) {
    std::vector<std::string> out;
    glob_t found;
    if (glob(pattern.c_str(), 0, nullptr, &found) == 0)
        for (size_t i = 0; i < found.gl_pathc; ++i) out.push_back(found.gl_pathv[i]);
    globfree(&found);
    std::sort(out.begin(), out.end(), naturalLess);
    return out;
}

// ---------------------------------------------------------------- config/paths.conf 읽기
// "이름 = 경로", "이름 += 경로", "$이름" (앞에서 정한 값), "#" 주석.  돌려주는 값 = 이름 -> 경로 목록 (적힌 순서)
inline bool readPathsConf(const std::string& path, std::map<std::string, std::vector<std::string>>& values) {
    std::ifstream in(path);
    if (!in) { std::cerr << "[paths] 입력 목록을 열 수 없다: " << path << "   (매크로는 macros 폴더에서 돌린다)" << std::endl; return false; }
    std::string line;
    while (std::getline(in, line)) {
        const auto body = trim(line.substr(0, line.find('#')));
        if (body.empty()) continue;
        const auto eq = body.find('=');
        if (eq == std::string::npos) continue;
        const bool append = eq > 0 && body[eq - 1] == '+';
        const auto name = trim(body.substr(0, append ? eq - 1 : eq));
        auto value = trim(body.substr(eq + 1));
        for (size_t at = value.find('$'); at != std::string::npos; at = value.find('$', at)) {    // $이름 을 그 값으로
            size_t end = at + 1;
            while (end < value.size() && (std::isalnum(static_cast<unsigned char>(value[end])) || value[end] == '_')) ++end;
            const auto ref = value.substr(at + 1, end - at - 1);
            const auto it = values.find(ref);
            if (it == values.end() || it->second.empty()) { std::cerr << "[paths] $" << ref << " 이 앞에 없다: " << line << std::endl; return false; }
            value.replace(at, end - at, it->second[0]);
            at += it->second[0].size();
        }
        if (!append) values[name].clear();
        else values[name];
        if (!value.empty()) values[name].push_back(value);
    }
    return true;
}

// ---------------------------------------------------------------- 조건 묶음 풀기
// 매크로 맨 위의 조건 묶음을 표본 이름에 맞는 조건 글 (한 줄에 "이름 = 값") 로 푼다. run_skim.py (config/skimtools.py 의 cuts_text) 와 같은 규칙:
//   이름에 _MC_ 가 있으면 MC, PbPb 가 있으면 PbPb.  질량 창은 데이터면 MASS_DATA, MC 면 MASS_MC.
//   GEN_MATCH, WRITE_GEN 은 MC 에만.  BRANCHES 는 MC 와 Run2 는 full, Run3 데이터는 BRANCHES_DATA.  RUN_RANGE 는 데이터만, HIBIN 은 PbPb 만
inline std::string resolveConditions(const Conditions& c, const std::string& sample) {
    const bool isMC = sample.find("_MC_") != std::string::npos, isPbPb = sample.find("PbPb") != std::string::npos;
    const bool isRun3 = sample.rfind("Run3", 0) == 0;
    auto on = [](const Value& v) { const auto l = lower(v.text); return l == "1" || l == "true"; };
    auto upper = [](std::string s) { for (auto& ch : s) ch = std::toupper(static_cast<unsigned char>(ch)); return s; };
    const std::vector<std::pair<std::string, std::string>> lines = {
        {"IS_MC", isMC ? "1" : "0"}, {"IS_PBPB", isPbPb ? "1" : "0"},
        {"RUN_RANGE", isMC ? "none" : c.RUN_RANGE.text},
        {"EVT_TRIG_BITS", c.EVT_TRIG_BITS.text}, {"ZVTX_MAX", c.ZVTX_MAX.text}, {"HIBIN", isPbPb ? c.HIBIN.text : "none"},
        {"MASS", isMC ? c.MASS_MC.text : c.MASS_DATA.text}, {"SIGN", upper(c.SIGN.text)},
        {"QQ_PT", c.QQ_PT.text}, {"QQ_ABSY_MAX", c.QQ_ABSY_MAX.text}, {"VTXPROB_MIN", c.VTXPROB_MIN.text},
        {"QQ_TRIG_BITS", c.QQ_TRIG_BITS.text}, {"MU_TRIG_BITS", c.MU_TRIG_BITS.text},
        {"MUON_MASK", isNone(c.MUON_MASK.text) ? "0" : c.MUON_MASK.text}, {"MU_NTRK_MIN", c.MU_NTRK_MIN.text}, {"MU_NPIX_MIN", c.MU_NPIX_MIN.text},
        {"MU_DXY_MAX", c.MU_DXY_MAX.text}, {"MU_DZ_MAX", c.MU_DZ_MAX.text},
        {"MU_ACC", lower(c.MU_ACC.text)}, {"MU_ETA_MAX", c.MU_ETA_MAX.text}, {"MU_ETA_SPLIT", c.MU_ETA_SPLIT.text},
        {"MU_PT_MID", c.MU_PT_MID.text}, {"MU_PT_FWD", c.MU_PT_FWD.text},
        {"GEN_MATCH", on(c.GEN_MATCH) && isMC ? "1" : "0"},
        {"WRITE_GEN", on(c.WRITE_GEN) && isMC && isRun3 ? "1" : "0"},
        {"BRANCHES", (isMC || !isRun3) ? "full" : lower(c.BRANCHES_DATA.text)},
        {"POLARIZATION", on(c.POLARIZATION) && isRun3 ? "1" : "0"}, {"EP_INDEX", c.EP_INDEX.text},
        {"EXTRA_CUT", c.EXTRA_CUT.text},
    };
    std::ostringstream os;
    for (const auto& kv : lines) {
        os << kv.first << std::string(kv.first.size() < 14 ? 14 - kv.first.size() : 0, ' ') << " = " << normalValue(kv.first, kv.second) << "\n";
    }
    return os.str();
}

// ---------------------------------------------------------------- 출력 파일 이름 짓기
// 조건을 이름에 담는다. 기존 스킴·RooDataSet 파일과 같은 규칙이다: 소수점은 p (2p5), 범위는 _ (m2p5_4p4, y0_2p4, cent0_180), 끝에 날짜.
//   OniaSkim_Run3_PbPb2023_Data_isMC0_m2p5_4p4_pt0_50_y0_2p4_cent0_180_trkMu_muPt3p5_1p5_OS_slim_Effw0_Accw0_All_261225.root
//     isMC0 / isMC1        데이터 / MC
//     m, pt, y, cent       질량 창, dimuon pT, |y|, hiBin 범위 (쓰지 않는 조건의 낱말은 빠진다)
//     trkMu / glbMu        뮤온 종류 (MUON_MASK 8 / 10.  2 는 glbOnlyMu)
//     muPt3p5_1p5          뮤온 acceptance: step 의 pT 하한 (mid, fwd).  lowPtAcc = pp 저 pT 지도, run2Acc = 2018 J/psi
//     OS / SS / allSign    dimuon 부호
//     evtTrig, qqTrig, muTrig   요구한 trigger bit (요구하지 않으면 빠진다)
//     genMatch, pol, slim, run<처음>_<끝>, extraCut   gen 짝 요구 (MC), polarization, 데이터 slim branch, run 범위, 추가 조건이 있을 때
//     Effw0_Accw0          효율·acceptance 가중치를 넣지 않았다 (이 코드는 항상 0)
//     All / evt0_30000 / files1   표본 전체 / 사건 범위 [처음, 끝) / 경로로 직접 준 파일 수
//     261225               만든 날 (yymmdd)
inline std::string numberWord(double x) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%g", x);
    std::string word = buffer;
    for (auto& ch : word) ch = (ch == '.') ? 'p' : (ch == '-') ? 'm' : ch;
    return word;
}
inline std::string bitsWord(ULong64_t mask) {
    std::string word;
    for (int bit = 0; bit < 64; ++bit) if (mask & (1ULL << bit)) word += (word.empty() ? "" : "-") + std::to_string(bit);
    return word;
}
// first, last = 돌릴 사건 범위 (정리된 값), wholeSample = paths.conf 의 표본 전체를 입력으로 썼는가
inline std::string autoName(const Job& job, Long64_t first, Long64_t last, bool wholeSample) {
    const Cuts& c = job.cuts;
    std::string name = "OniaSkim_" + job.sample + "_isMC" + (c.isMC ? "1" : "0");
    if (c.useMass) name += "_m" + numberWord(c.massMin) + "_" + numberWord(c.massMax);
    if (c.usePt) name += "_pt" + numberWord(c.ptMin) + "_" + numberWord(c.ptMax);
    if (c.absYMax >= 0) name += "_y0_" + numberWord(c.absYMax);
    if (c.isPbPb && c.useHiBin) name += "_cent" + std::to_string(c.hiBinMin) + "_" + std::to_string(c.hiBinMax);
    if (c.muonMask) name += c.muonMask == 8 ? "_trkMu" : c.muonMask == 10 ? "_glbMu" : c.muonMask == 2 ? "_glbOnlyMu" : "_muMask" + std::to_string(c.muonMask);
    if (c.accType == 1) name += "_muPt" + numberWord(c.muPtMid) + "_" + numberWord(c.muPtFwd);
    else if (c.accType == 2) name += "_lowPtAcc";
    else if (c.accType == 3) name += "_run2Acc";
    name += c.sign == 0 ? "_OS" : c.sign == 1 ? "_SS" : "_allSign";
    if (c.evtTrigMask) name += "_evtTrig" + bitsWord(c.evtTrigMask);
    if (c.qqTrigMask) name += "_qqTrig" + bitsWord(c.qqTrigMask);
    if (c.muTrigMask) name += "_muTrig" + bitsWord(c.muTrigMask);
    if (c.isMC && c.genMatch) name += "_genMatch";
    if (c.polarization) name += "_pol";
    if (!c.isMC && c.slim) name += "_slim";
    if (c.useRun) name += "_run" + std::to_string(c.runMin) + "_" + std::to_string(c.runMax);
    if (!c.extraCut.empty()) name += "_extraCut";
    name += "_Effw0_Accw0";
    const bool allEvents = first == 0 && last == job.nInput;
    if (wholeSample && allEvents) name += "_All";
    if (!wholeSample) name += "_files" + std::to_string(job.files.size());
    if (!allEvents) name += "_evt" + std::to_string(first) + "_" + std::to_string(last);
    char date[16];
    const std::time_t now = std::time(nullptr);
    std::strftime(date, sizeof(date), "%y%m%d", std::localtime(&now));
    return name + "_" + date + ".root";
}

// ---------------------------------------------------------------- 할 일 정하기
inline bool looksLikeSampleName(const std::string& text) {
    return !text.empty() && text.find('/') == std::string::npos && text.find(".root") == std::string::npos &&
           text.find(',') == std::string::npos && text.find('*') == std::string::npos;
}

// macro = "SkimRun3" 또는 "SkimRun2" (화면에 찍는 이름, 표본 이름이 맞는지 볼 때 쓴다)
inline bool prepareJob(Job& job, const std::string& macro, const std::string& input, const std::string& output, Long64_t first, Long64_t last,
                       const std::string& cutFile, const HandSettings& s) {
    const std::string tag = "[" + macro + "] ";
    // ---- run_skim.py 가 부른 경우: 받은 그대로
    if (!cutFile.empty()) {
        job.files = splitList(input, ',');
        job.output = output;
        job.first = first < 0 ? 0 : first;
        job.last = last;
        job.where = cutFile;
        return job.cuts.read(cutFile);
    }
    // ---- 손으로 돌리는 경우: 매크로 맨 위의 값
    job.byHand = true;
    job.sample = looksLikeSampleName(input) ? input : s.sample;
    const std::string run = macro == "SkimRun3" ? "Run3" : "Run2";
    if (job.sample.rfind(run + "_pp", 0) != 0 && job.sample.rfind(run + "_PbPb", 0) != 0) {
        std::cerr << tag << "표본 이름은 " << run << "_pp 또는 " << run << "_PbPb 로 시작해야 한다: " << job.sample
                  << "   (" << (run == "Run3" ? "Run2 는 SkimRun2.C" : "Run3 는 SkimRun3.C") << ")" << std::endl;
        return false;
    }
    const bool isPbPb = job.sample.find("PbPb") != std::string::npos;
    // 입력: 인자로 받은 경로 > 맨 위의 INPUT_FILES > paths.conf 의 표본 이름
    std::vector<std::string> patterns;
    std::string source;
    bool wholeSample = false;            // paths.conf 의 표본 전체를 입력으로 쓰는가 (출력 이름의 All 에 쓴다)
    if (!input.empty() && !looksLikeSampleName(input)) { patterns = splitList(input, ','); source = "인자로 받은 경로"; }
    else if (!s.inputFiles.empty()) { patterns = splitList(s.inputFiles, ','); source = "INPUT_FILES"; }
    else {
        std::map<std::string, std::vector<std::string>> paths;
        if (!readPathsConf(s.pathsConf, paths)) return false;
        const auto it = paths.find(job.sample);
        if (it == paths.end() || it->second.empty()) {
            std::cerr << tag << s.pathsConf << " 에 없는 표본: " << job.sample << "\n        있는 이름:";
            for (const auto& kv : paths) if (kv.first.rfind(run + "_", 0) == 0) std::cerr << " " << kv.first;
            std::cerr << std::endl;
            return false;
        }
        patterns = it->second;
        source = s.pathsConf + " 의 " + job.sample;
        wholeSample = true;
    }
    std::vector<std::string> candidates;
    for (const auto& pattern : patterns) {
        const auto found = expandPattern(pattern);
        if (found.empty()) std::cerr << tag << "[주의] 맞는 파일이 없다: " << pattern << std::endl;
        candidates.insert(candidates.end(), found.begin(), found.end());
    }
    // 파일마다 열어 사건 수를 센다. 열 수 없거나 (잘린 파일) 트리가 없는 파일, 빈 파일은 건너뛴다
    std::cout << tag << "입력 " << candidates.size() << " 파일 (" << source << ") 의 사건 수를 센다" << std::endl;
    std::ostringstream inputs;
    int nBad = 0, nEmpty = 0;
    for (const auto& path : candidates) {
        Long64_t n = -1;
        if (TFile* f = TFile::Open(path.c_str())) {
            if (!f->IsZombie()) if (auto* t = dynamic_cast<TTree*>(f->Get("hionia/myTree"))) n = t->GetEntries();
            delete f;
        }
        char count[32];
        snprintf(count, sizeof(count), "%12lld", n < 0 ? 0LL : n);
        inputs << "#   " << count << "  " << path << (n < 0 ? "   (열 수 없어 건너뜀)" : "") << "\n";
        if (n < 0) { ++nBad; std::cerr << tag << "[주의] 열 수 없어 건너뛴다: " << path << std::endl; continue; }
        if (n == 0) { ++nEmpty; continue; }
        job.files.push_back(path);
        job.entries.push_back(n);
        job.nInput += n;
    }
    job.inputLines = inputs.str();
    if (job.files.empty()) { std::cerr << tag << "읽을 수 있는 입력이 없다" << std::endl; return false; }
    job.first = first == -2 ? s.firstEvent : first;
    job.last = last == -2 ? s.lastEvent : last;
    if (job.first < 0) job.first = 0;
    if (job.last < 0 || job.last > job.nInput) job.last = job.nInput;
    if (job.first > job.last) job.first = job.last;
    // 조건: 매크로 맨 위의 묶음을 표본 종류에 맞게 푼다
    job.where = "macros/" + macro + ".C 맨 위의 " + (isPbPb ? "PbPb 조건" : "pp 조건");
    const std::string text = resolveConditions(isPbPb ? s.pbpb : s.pp, job.sample);
    if (!job.cuts.readText("# " + job.sample + " 의 스킴 조건 (" + job.where + " 에서)\n" + text)) return false;
    // 출력: 인자 > 맨 위의 OUTPUT_FILE > OUT_DIR 폴더에 조건을 담아 지은 이름 (autoName)
    job.output = !output.empty() ? output : !s.outputFile.empty() ? s.outputFile
               : s.outDir + "/" + autoName(job, job.first, job.last, wholeSample);
    gSystem->mkdir(gSystem->DirName(job.output.c_str()), kTRUE);
    std::cout << tag << "표본 " << job.sample << ": 읽을 파일 " << job.files.size() << " 개, " << job.nInput << " 사건"
              << (nBad ? "  (열 수 없는 파일 " + std::to_string(nBad) + " 개)" : "") << (nEmpty ? "  (빈 파일 " + std::to_string(nEmpty) + " 개)" : "") << std::endl;
    std::cout << tag << "출력 " << job.output << std::endl;
    std::cout << tag << "조건 (" << job.where << ")\n" << text;
    return true;
}

}  // namespace Skim

// 매크로 맨 위에서 쓰는 이름
const Skim::NoneType NONE{};          // 그 조건을 쓰지 않는다

// 맨 위에서 주석으로 둔 값 (INPUT_FILES, OUTPUT_FILE) 의 기본값.
// 매크로는 ::INPUT_FILES 로 읽는다: 맨 위에 그 이름이 있으면 그 값, 없으면 (주석이면) 여기의 빈 값이 된다.
namespace SkimUnset { const std::string INPUT_FILES = "", OUTPUT_FILE = ""; }
using namespace SkimUnset;
#endif
