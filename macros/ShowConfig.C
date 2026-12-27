// =====================================================================================
// ShowConfig.C — 스킴 파일 안에 적힌 기록 (skimConfig: 만든 때, 입력 OniaTree 목록, 스킴 조건) 을 화면에 찍는다.
//   root -l -b -q 'ShowConfig.C("스킴.root")'
// =====================================================================================
#include <iostream>
#include "TFile.h"
#include "TNamed.h"
#include "TString.h"
#include "TSystem.h"

int ShowConfig(const char* skimPath) {
    TString found = skimPath;                      // 경로에 * 가 있으면 맞는 것 중 가장 새 파일을 본다
    if (found.Contains("*")) found = gSystem->GetFromPipe(Form("ls -t %s 2>/dev/null | head -1", skimPath));
    const char* skimFile = found.Data();
    TFile* f = TFile::Open(skimFile);
    if (!f || f->IsZombie()) { std::cerr << "[ShowConfig] 열 수 없다: " << skimFile << std::endl; return 1; }
    auto* config = dynamic_cast<TNamed*>(f->Get("skimConfig"));
    std::cout << "---- skimConfig 시작 (" << skimFile << ")" << std::endl;
    if (config) std::cout << config->GetTitle() << std::endl;
    std::cout << "---- skimConfig 끝" << std::endl;
    if (!config) std::cerr << "[ShowConfig] 이 파일에는 skimConfig 가 없다" << std::endl;
    delete f;
    return 0;
}
