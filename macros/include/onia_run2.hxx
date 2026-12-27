#ifndef SKIMED_FINAL_ONIA_RUN2_HXX
#define SKIMED_FINAL_ONIA_RUN2_HXX
// =====================================================================================
// Run2 (5.02 TeV, pp 2017 · PbPb 2018) OniaTree 를 읽는 구조체.
// Run3 와 다른 점: 4-momentum 이 TClonesArray (TLorentzVector) 이고, MC 에는 runNb, LS 가 없다.
// 스킴에 필요한 branch 만 읽는다. 없는 branch (pp 의 Centrality, MC 의 runNb ...) 는 기본값으로 둔다.
// jpsi_2603/SkimTree_Event_*.C 가 읽던 branch 와 같다.
// =====================================================================================

#include <cstring>
#include "TClonesArray.h"
#include "TLeaf.h"
#include "TLorentzVector.h"
#include "TTree.h"

namespace Run2 {

constexpr int kMaxCand = 1000;

struct OniaTree {
    UInt_t eventNb = 0, runNb = 0, LS = 0;
    Float_t zVtx = 0;
    Int_t Centrality = -1;
    Float_t SumET_HF = -1;
    ULong64_t HLTriggers = 0;
    Short_t Reco_QQ_size = 0, Reco_mu_size = 0;
    TClonesArray* Reco_QQ_4mom = nullptr;
    TClonesArray* Reco_mu_4mom = nullptr;
    Short_t Reco_QQ_sign[kMaxCand], Reco_QQ_mupl_idx[kMaxCand], Reco_QQ_mumi_idx[kMaxCand], Reco_QQ_whichGen[kMaxCand];
    ULong64_t Reco_QQ_trig[kMaxCand], Reco_mu_trig[kMaxCand];
    Float_t Reco_QQ_VtxProb[kMaxCand], Reco_QQ_ctau[kMaxCand], Reco_QQ_ctauErr[kMaxCand], Reco_QQ_ctau3D[kMaxCand], Reco_QQ_ctauErr3D[kMaxCand];
    Int_t Reco_mu_SelectionType[kMaxCand], Reco_mu_nTrkWMea[kMaxCand], Reco_mu_nPixWMea[kMaxCand];
    Float_t Reco_mu_dxy[kMaxCand], Reco_mu_dz[kMaxCand];
    Float_t Gen_weight = 1;
    bool hasRun = false, hasHF = false, hasCentrality = false, hasWhichGen = false, hasGenWeight = false;

    template <class T, class V>
    static bool bind(T* t, const char* name, V* address) {
        if (!t->GetBranch(name)) return false;
        t->SetBranchStatus(name, 1);
        t->SetBranchAddress(name, address);
        return true;
    }

    // 있는 branch 만 연결한다. 꼭 있어야 하는 것이 없으면 false.
    template <class T>
    bool setTree(T* t, bool isMC) {
        std::memset(Reco_QQ_whichGen, 0, sizeof(Reco_QQ_whichGen));
        t->SetBranchStatus("*", 0);
        bool ok = true;
        bind(t, "eventNb", &eventNb);
        hasRun = bind(t, "runNb", &runNb);
        bind(t, "LS", &LS);
        ok &= bind(t, "zVtx", &zVtx);
        hasCentrality = bind(t, "Centrality", &Centrality);
        hasHF = bind(t, "SumET_HF", &SumET_HF);
        ok &= bind(t, "HLTriggers", &HLTriggers);
        ok &= bind(t, "Reco_QQ_size", &Reco_QQ_size);
        ok &= bind(t, "Reco_mu_size", &Reco_mu_size);
        ok &= bind(t, "Reco_QQ_4mom", &Reco_QQ_4mom);
        ok &= bind(t, "Reco_mu_4mom", &Reco_mu_4mom);
        ok &= bind(t, "Reco_QQ_sign", Reco_QQ_sign);
        ok &= bind(t, "Reco_QQ_mupl_idx", Reco_QQ_mupl_idx);
        ok &= bind(t, "Reco_QQ_mumi_idx", Reco_QQ_mumi_idx);
        ok &= bind(t, "Reco_QQ_trig", Reco_QQ_trig);
        ok &= bind(t, "Reco_mu_trig", Reco_mu_trig);
        ok &= bind(t, "Reco_QQ_VtxProb", Reco_QQ_VtxProb);
        ok &= bind(t, "Reco_QQ_ctau", Reco_QQ_ctau);
        ok &= bind(t, "Reco_QQ_ctauErr", Reco_QQ_ctauErr);
        ok &= bind(t, "Reco_QQ_ctau3D", Reco_QQ_ctau3D);
        ok &= bind(t, "Reco_QQ_ctauErr3D", Reco_QQ_ctauErr3D);
        ok &= bind(t, "Reco_mu_SelectionType", Reco_mu_SelectionType);
        ok &= bind(t, "Reco_mu_nTrkWMea", Reco_mu_nTrkWMea);
        ok &= bind(t, "Reco_mu_nPixWMea", Reco_mu_nPixWMea);
        ok &= bind(t, "Reco_mu_dxy", Reco_mu_dxy);
        ok &= bind(t, "Reco_mu_dz", Reco_mu_dz);
        if (isMC) {
            hasWhichGen = bind(t, "Reco_QQ_whichGen", Reco_QQ_whichGen);
            hasGenWeight = bind(t, "Gen_weight", &Gen_weight);
        }
        return ok;
    }
};

// 이 매크로가 읽을 수 있는 형식인가: 후보 수 branch 가 Short_t (reco 가 있는 Run2 OniaTree).
// 2015 GEN-only 파일은 Int_t 이고 reco 후보가 없어 스킴 대상이 아니다.
inline bool formatOK(TTree* tree) {
    TLeaf* leaf = tree->GetLeaf("Reco_QQ_size");
    return leaf && std::string(leaf->GetTypeName()) == "Short_t" && tree->GetBranch("Reco_QQ_mupl_idx");
}

}  // namespace Run2
#endif
