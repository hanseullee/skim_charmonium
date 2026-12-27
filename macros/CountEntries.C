// =====================================================================================
// CountEntries.C — 목록 파일 (한 줄에 경로 하나) 의 OniaTree 마다 사건 수를 "ENTRIES <수> <경로>" 로 찍는다. 열 수 없으면 -1.
//   root -l -b -q 'CountEntries.C("목록.txt")'
// =====================================================================================
#include <fstream>
#include <iostream>
#include <string>
#include "TFile.h"
#include "TTree.h"

int CountEntries(const char* listFile, const char* treeName = "hionia/myTree") {
    std::ifstream in(listFile);
    std::string path;
    while (std::getline(in, path)) {
        if (path.empty()) continue;
        Long64_t n = -1;
        if (TFile* f = TFile::Open(path.c_str())) {
            if (!f->IsZombie()) {
                if (auto* t = dynamic_cast<TTree*>(f->Get(treeName))) n = t->GetEntries();
            }
            delete f;
        }
        std::cout << "ENTRIES " << n << " " << path << std::endl;
    }
    return 0;
}
