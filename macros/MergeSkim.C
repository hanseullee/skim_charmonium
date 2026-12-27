// =====================================================================================
// MergeSkim.C — 조각 스킴 파일들을 한 파일로 합친다 (트리는 이어 붙이고 histogram 은 더한다).
//   root -l -b -q 'MergeSkim.C+("조각 목록.txt", "출력.root")'      # 목록은 한 줄에 조각 파일 하나
// 셋째 인자 (글 파일) 를 주면 그 내용이 합친 파일의 skimConfig 가 된다. 주지 않으면 첫 조각에 적힌 조건을 옮겨 적는다.
// =====================================================================================
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "TFile.h"
#include "TFileMerger.h"
#include "TKey.h"
#include "TNamed.h"
#include "TTree.h"

int MergeSkim(const char* listFile, const char* outputFile, const char* configTextFile = "") {
    TTree::SetMaxTreeSize(1000000000000LL);   // 1 TB: 큰 스킴도 파일 하나로
    std::vector<std::string> chunks;
    {
        std::ifstream in(listFile);
        std::string path;
        while (std::getline(in, path)) if (!path.empty()) chunks.push_back(path);
    }
    const int nFiles = chunks.size();
    if (nFiles == 0) { std::cerr << "[MergeSkim] 합칠 chunk 가 없다: " << listFile << std::endl; return 1; }

    // 합친 파일의 압축 설정을 chunk 와 같게 한다. 다르면 TFileMerger 가 모든 basket 을 풀었다 다시 압축해 10 배쯤 느리다.
    int compression = 101;
    if (TFile* first = TFile::Open(chunks[0].c_str())) {
        compression = first->GetCompressionSettings();
        delete first;
    }
    TFileMerger merger(kFALSE, kFALSE);
    merger.SetFastMethod(kTRUE);
    merger.SetPrintLevel(0);
    if (!merger.OutputFile(outputFile, "RECREATE", compression)) { std::cerr << "[MergeSkim] 출력 파일을 만들 수 없다: " << outputFile << std::endl; return 1; }
    for (const auto& path : chunks) {
        if (!merger.AddFile(path.c_str(), kFALSE)) { std::cerr << "[MergeSkim] 열 수 없는 chunk: " << path << std::endl; return 1; }
    }
    merger.AddObjectNames("skimConfig");
    if (!merger.PartialMerge(TFileMerger::kAll | TFileMerger::kRegular | TFileMerger::kSkipListed)) {
        std::cerr << "[MergeSkim] 합치기 실패" << std::endl;
        return 1;
    }

    // 조건 글을 한 번만 쓰고, 합친 트리의 줄 수를 찍는다
    TFile* f = TFile::Open(outputFile, "UPDATE");
    if (!f || f->IsZombie()) { std::cerr << "[MergeSkim] 합친 파일을 다시 열 수 없다" << std::endl; return 1; }
    std::string text;
    if (configTextFile && configTextFile[0]) {
        std::ifstream cfg(configTextFile);
        std::stringstream ss;
        ss << cfg.rdbuf();
        text = ss.str();
    } else if (TFile* first = TFile::Open(chunks[0].c_str())) {       // 글 파일을 주지 않았다: 첫 조각에 적힌 조건을 옮겨 적는다
        if (auto* config = dynamic_cast<TNamed*>(first->Get("skimConfig"))) {
            const std::string stored = config->GetTitle();
            const size_t at = stored.find("# ---- 입력");                // 그 뒤가 조건이다 (앞의 입력 목록과 사건 수는 조각 하나의 것이라 뺀다)
            text = "# 조각 " + std::to_string(nFiles) + " 개를 합쳤다 (MergeSkim.C). 조건은 첫 조각의 기록에서 옮겼다\n"
                   + (at == std::string::npos ? stored : stored.substr(at));
        }
        delete first;
    }
    f->cd();                                   // 위에서 첫 조각을 열었다 닫았으므로, 쓸 곳을 합친 파일로 되돌린다
    TNamed("skimConfig", text.c_str()).Write();
    std::cout << "[MergeSkim] " << nFiles << " files -> " << outputFile << std::endl;
    for (const char* name : {"skimOnia", "skimOniaGen", "mmepevt", "skimLumi"}) {
        if (auto* t = dynamic_cast<TTree*>(f->Get(name))) std::cout << "MERGED " << name << " " << t->GetEntries() << std::endl;
    }
    f->Close();
    return 0;
}
