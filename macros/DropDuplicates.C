// =====================================================================================
// DropDuplicates.C — 조각 파일들에서 두 번 들어 있는 사건 (같은 run, LS, event) 의 둘째부터를 지운다. 조각 파일을 고쳐 쓴다.
//   root -l -b -q 'DropDuplicates.C+("조각 목록.txt")'              # 목록에서 먼저 나온 것을 남긴다
// 끝에 찍는 줄:  "DROPPED <사건 수> <후보 수> <다시 쓴 조각 수>",  "AFTER <남은 줄 수> <남은 후보 수>"
// =====================================================================================
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "TFile.h"
#include "TH1.h"
#include "TKey.h"
#include "TSystem.h"
#include "TTree.h"

#include "include/skim_cuts.hxx"

namespace {

using Key = std::pair<ULong64_t, ULong64_t>;      // (run << 32 | LS, event)
struct KeyHash { size_t operator()(const Key& k) const { return std::hash<ULong64_t>()(k.first * 0x9E3779B97F4A7C15ULL ^ k.second); } };

struct EventGroup { Key key; Long64_t first; int rows; int cands; };

// chunk 하나의 사건 목록. skimOnia: 같은 (run, LS, event) 가 이어진 줄들이 한 사건.  mmepevt: 한 줄이 한 사건.
bool readEvents(const std::string& path, std::vector<EventGroup>& events, std::string& treeName) {
    events.clear();
    TFile* f = TFile::Open(path.c_str());
    if (!f || f->IsZombie()) { std::cerr << "[DropDuplicates] 열 수 없다: " << path << std::endl; return false; }
    if (auto* t = dynamic_cast<TTree*>(f->Get("skimOnia"))) {
        treeName = "skimOnia";
        UInt_t run = 0, ls = 0, event = 0;
        t->SetBranchStatus("*", 0);
        for (const char* b : {"runNb", "LS", "eventNb"}) t->SetBranchStatus(b, 1);
        t->SetBranchAddress("runNb", &run); t->SetBranchAddress("LS", &ls); t->SetBranchAddress("eventNb", &event);
        for (Long64_t i = 0; i < t->GetEntries(); ++i) {
            t->GetEntry(i);
            const Key key((ULong64_t(run) << 32) | ls, event);
            if (!events.empty() && events.back().key == key) { ++events.back().rows; ++events.back().cands; }
            else events.push_back({key, i, 1, 1});
        }
    } else if (auto* t2 = dynamic_cast<TTree*>(f->Get("mmepevt"))) {
        treeName = "mmepevt";
        Int_t run = 0, ls = 0, event = 0, nDimu = 0;
        t2->SetBranchStatus("*", 0);
        for (const char* b : {"runN", "lumi", "event", "nDimu"}) t2->SetBranchStatus(b, 1);
        t2->SetBranchAddress("runN", &run); t2->SetBranchAddress("lumi", &ls); t2->SetBranchAddress("event", &event); t2->SetBranchAddress("nDimu", &nDimu);
        for (Long64_t i = 0; i < t2->GetEntries(); ++i) {
            t2->GetEntry(i);
            events.push_back({Key((ULong64_t(UInt_t(run)) << 32) | UInt_t(ls), ULong64_t(UInt_t(event))), i, 1, nDimu});
        }
    } else { std::cerr << "[DropDuplicates] skimOnia 도 mmepevt 도 없다: " << path << std::endl; delete f; return false; }
    delete f;
    return true;
}

// chunk 를 다시 쓴다: drop[i] 인 줄을 뺀다. 다른 트리와 histogram 은 그대로 옮긴다.
bool rewrite(const std::string& path, const std::string& treeName, const std::vector<char>& drop, Long64_t droppedEvents, Long64_t droppedCands) {
    TFile* fin = TFile::Open(path.c_str());
    const std::string tmp = path + ".dedup";
    TFile* fout = TFile::Open(tmp.c_str(), "recreate", "", fin->GetCompressionSettings());
    if (!fin || !fout || fout->IsZombie()) return false;
    std::unordered_set<std::string> done;
    for (auto* k : *fin->GetListOfKeys()) {
        const std::string name = k->GetName();
        if (!done.insert(name).second) continue;              // 같은 이름의 옛 cycle 은 건너뛴다
        TObject* obj = fin->Get(name.c_str());
        fout->cd();
        if (name == treeName) {
            auto* t = static_cast<TTree*>(obj);
            TTree* kept = t->CloneTree(0);
            for (Long64_t i = 0; i < t->GetEntries(); ++i) {
                if (drop[i]) continue;
                t->GetEntry(i);
                kept->Fill();
            }
            kept->Write();
        } else if (obj->InheritsFrom(TTree::Class())) {
            static_cast<TTree*>(obj)->CloneTree(-1, "fast")->Write();
        } else if (name == "hCutflow") {
            auto* h = static_cast<TH1*>(obj);
            h->SetBinContent(Skim::kCandUnique + 1, h->GetBinContent(Skim::kCandUnique + 1) - droppedCands);
            h->SetBinContent(Skim::kEvtStored + 1, h->GetBinContent(Skim::kEvtStored + 1) - droppedEvents);
            h->Write();
        } else {
            obj->Write(name.c_str());
        }
    }
    fout->Close();
    fin->Close();
    return gSystem->Rename(tmp.c_str(), path.c_str()) == 0;
}

}  // namespace

int DropDuplicates(const char* listFile) {
    std::vector<std::string> chunks;
    {
        std::ifstream in(listFile);
        std::string path;
        while (std::getline(in, path)) if (!path.empty()) chunks.push_back(path);
    }
    // 1) 모든 사건의 열쇠를 모아 두 번 이상 나오는 것을 찾는다
    std::vector<Key> all;
    std::vector<EventGroup> events;
    std::string treeName;
    for (const auto& path : chunks) {
        if (!readEvents(path, events, treeName)) return 1;
        for (const auto& e : events) all.push_back(e.key);
    }
    std::sort(all.begin(), all.end());
    std::unordered_set<Key, KeyHash> duplicated;
    for (size_t i = 1; i < all.size(); ++i) if (all[i] == all[i - 1]) duplicated.insert(all[i]);
    std::cout << "[DropDuplicates] " << chunks.size() << " chunks, " << all.size() << " events, " << duplicated.size() << " events appear more than once" << std::endl;
    all.clear();
    all.shrink_to_fit();

    // 2) 먼저 나온 것을 남기고 나중 것을 지운다
    std::unordered_set<Key, KeyHash> seen;
    Long64_t droppedEvents = 0, droppedCands = 0, rowsAfter = 0, candsAfter = 0;
    int rewritten = 0;
    for (const auto& path : chunks) {
        if (!readEvents(path, events, treeName)) return 1;
        Long64_t nRows = 0, chunkEvents = 0, chunkCands = 0;
        for (const auto& e : events) nRows += e.rows;
        std::vector<char> drop(nRows, 0);
        for (const auto& e : events) {
            const bool again = duplicated.count(e.key) && !seen.insert(e.key).second;
            if (!again) { rowsAfter += e.rows; candsAfter += e.cands; continue; }
            for (int r = 0; r < e.rows; ++r) drop[e.first + r] = 1;
            ++chunkEvents;
            chunkCands += e.cands;
        }
        if (chunkEvents == 0) continue;
        if (!rewrite(path, treeName, drop, chunkEvents, chunkCands)) { std::cerr << "[DropDuplicates] 다시 쓰지 못했다: " << path << std::endl; return 1; }
        droppedEvents += chunkEvents;
        droppedCands += chunkCands;
        ++rewritten;
    }
    std::cout << "DROPPED " << droppedEvents << " " << droppedCands << " " << rewritten << std::endl;
    std::cout << "AFTER " << rowsAfter << " " << candsAfter << std::endl;
    return 0;
}
