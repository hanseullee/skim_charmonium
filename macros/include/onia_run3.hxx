#ifndef SKIMED_FINAL_ONIA_RUN3_HXX
#define SKIMED_FINAL_ONIA_RUN3_HXX
// =====================================================================================
// Run3 (5.36 TeV, pp 2024 · PbPb 2023) OniaTree 를 읽는 구조체와, 스킴 출력 (skimOnia) 의 branch 정의.
//
//   읽기  : oniaTree / oniaTreeMC      hionia/myTree 의 branch (4-momentum 이 std::vector<float>)
//           bindReco, bindGen          있는 branch 만 연결한다 (표본마다 없는 branch 가 있다)
//   쓰기  : oniaTreeFlat               skimOnia: dimuon 후보 하나가 한 줄 (데이터, full)
//           oniaTreeFlatMCReco         skimOnia: MC (짝지어진 gen 정보 포함)
//           oniaTreeFlatMCGen          skimOniaGen: gen dimuon 하나가 한 줄
//           setSlimTree                PbPb·pp 데이터의 slim branch 묶음 (R_AA 분석이 읽는 것만)
//           EventExtra                 PbPb: hiBin (표로 다시 계산), Ncoll, weight
//           PolExtra, polarizationAngles   POLARIZATION = 1 일 때의 각도 branch
//
// 구조체의 멤버·branch 이름·형은 PsiROO Include/TreeModel/v1/onia.hxx 를 그대로 옮겼다
// (기존 스킴 /data/Oniatree/charmonium_files/skim/OniaSkim_Run3_* 과 같은 branch 가 되도록).
// 바꾼 곳은 두 군데: copyVal 이 HLTriggers 를 채우고, MC 의 Reco_mupl/mumi_whichGen 이 gen 뮤온 번호를 담는다.
// =====================================================================================

#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include "TTree.h"
#include "TLorentzVector.h"
#include "TVector3.h"
#include "Math/Vector4D.h"

#include "centrality.hxx"

#define __MAXCAND__ 1000

inline double rapidity(double pt, double eta, double phi, double mass) {
    return ROOT::Math::LorentzVector<ROOT::Math::PtEtaPhiM4D<Double32_t>>(pt, eta, phi, mass).Rapidity();
}

namespace DataFormat {

    // ================================================================ 읽기: OniaTree (hionia/myTree)
    struct oniaTree{
        protected:
            static const int MAXCAND = __MAXCAND__;
        public:

            // Basic variables
            unsigned int eventNb;
            unsigned int runNb;
            unsigned int LS;
            float zVtx;
            short nPV;
            short Ntracks;

            // Arrays with fixed or MAXCAND size
            unsigned int trigPrescale[21];
            ULong64_t HLTriggers;

            // Reco QQ variables
            short Reco_QQ_size;
            short Reco_QQ_type[MAXCAND];
            short Reco_QQ_sign[MAXCAND];
            std::vector<float>* Reco_QQ_4mom_pt = nullptr;
            std::vector<float>* Reco_QQ_4mom_eta = nullptr;
            std::vector<float>* Reco_QQ_4mom_phi = nullptr;
            std::vector<float>* Reco_QQ_4mom_m = nullptr;
            short Reco_QQ_mupl_idx[MAXCAND];
            short Reco_QQ_mumi_idx[MAXCAND];
            unsigned long Reco_QQ_trig[MAXCAND];
            float Reco_QQ_ctau[MAXCAND];
            float Reco_QQ_ctauErr[MAXCAND];
            float Reco_QQ_cosAlpha[MAXCAND];
            float Reco_QQ_ctau3D[MAXCAND];
            float Reco_QQ_ctauErr3D[MAXCAND];
            float Reco_QQ_cosAlpha3D[MAXCAND];
            float Reco_QQ_VtxProb[MAXCAND];
            float Reco_QQ_dca[MAXCAND];
            float Reco_QQ_MassErr[MAXCAND];
            TClonesArray *Reco_QQ_vtx = nullptr;  // Using ROOT TClonesArray

            // Reco mu variables
            short Reco_mu_size;
            short Reco_mu_type[MAXCAND];
            int Reco_mu_SelectionType[MAXCAND];
            short Reco_mu_charge[MAXCAND];
            std::vector<float>* Reco_mu_4mom_pt = nullptr;
            std::vector<float>* Reco_mu_4mom_eta = nullptr;
            std::vector<float>* Reco_mu_4mom_phi = nullptr;
            std::vector<float>* Reco_mu_4mom_m = nullptr;
            std::vector<float>* Reco_mu_L1_4mom_pt = nullptr;
            std::vector<float>* Reco_mu_L1_4mom_eta = nullptr;
            std::vector<float>* Reco_mu_L1_4mom_phi = nullptr;
            std::vector<float>* Reco_mu_L1_4mom_m = nullptr;
            unsigned long Reco_mu_trig[MAXCAND];

            // Boolean variables
            bool Reco_mu_InTightAcc[MAXCAND];
            bool Reco_mu_InLooseAcc[MAXCAND];
            bool Reco_mu_highPurity[MAXCAND];
            bool Reco_mu_TMOneStaTight[MAXCAND];
            bool Reco_mu_isPF[MAXCAND];
            bool Reco_mu_isTracker[MAXCAND];
            bool Reco_mu_isGlobal[MAXCAND];
            bool Reco_mu_isSoftCutBased[MAXCAND];
            float Reco_mu_softMvaRun3Value[MAXCAND];
            bool Reco_mu_isHybridSoft[MAXCAND];
            bool Reco_mu_isMediumCutBased[MAXCAND];
            bool Reco_mu_isTightCutBased[MAXCAND];

            // Additional Reco mu variables
            short Reco_mu_candType[MAXCAND];
            int Reco_mu_nPixValHits[MAXCAND];
            int Reco_mu_nMuValHits[MAXCAND];
            int Reco_mu_nTrkHits[MAXCAND];
            float Reco_mu_segmentComp[MAXCAND];
            float Reco_mu_kink[MAXCAND];
            float Reco_mu_localChi2[MAXCAND];
            float Reco_mu_validFraction[MAXCAND];
            float Reco_mu_normChi2_bestTracker[MAXCAND];
            float Reco_mu_normChi2_inner[MAXCAND];
            float Reco_mu_normChi2_global[MAXCAND];
            int Reco_mu_nPixWMea[MAXCAND];
            int Reco_mu_nTrkWMea[MAXCAND];
            int Reco_mu_StationsMatched[MAXCAND];
            float Reco_mu_dxy[MAXCAND];
            float Reco_mu_dxyErr[MAXCAND];
            float Reco_mu_dz[MAXCAND];
            float Reco_mu_dzErr[MAXCAND];
            float Reco_mu_ptErr_inner[MAXCAND];
    };

    struct oniaTreeMC : virtual public oniaTree{
        protected:
            static const int MAXCAND = __MAXCAND__;
        public:
            short Reco_QQ_whichGen[MAXCAND];
            short Reco_mu_whichGen[MAXCAND];
            float Gen_weight;
            float Gen_pthat;
            short Gen_QQ_size;
            std::vector<float>* Gen_QQ_4mom_pt = nullptr;
            std::vector<float>* Gen_QQ_4mom_eta = nullptr;
            std::vector<float>* Gen_QQ_4mom_phi = nullptr;
            std::vector<float>* Gen_QQ_4mom_m = nullptr;
            float Gen_QQ_ctau[MAXCAND];
            float Gen_QQ_ctau3D[MAXCAND];
            short Gen_QQ_mupl_idx[MAXCAND];
            short Gen_QQ_mumi_idx[MAXCAND];
            short Gen_QQ_whichRec[MAXCAND];
            int Gen_QQ_momId[MAXCAND] = {0};
            short Gen_mu_size;
            short Gen_mu_charge[MAXCAND];
            std::vector<float>* Gen_mu_4mom_pt = nullptr;
            std::vector<float>* Gen_mu_4mom_eta = nullptr;
            std::vector<float>* Gen_mu_4mom_phi = nullptr;
            std::vector<float>* Gen_mu_4mom_m = nullptr;
            short Gen_mu_whichRec[MAXCAND];
    };

    template <class T, class V>
    bool bindBranch(T* t, const char* name, V* address) {
        if (!t->GetBranch(name)) return false;
        t->SetBranchStatus(name, 1);
        t->SetBranchAddress(name, address);
        return true;
    }

    // PbPb 사건 값 (pp 에는 없다)
    struct EventVars {
        static constexpr int kMaxEP = 64;
        int Centrality = -1;    // OniaTree 를 만든 사람이 넣은 hiBin (비교용)
        float SumET_HF = -1.f;  // centrality 표에 넣는 값
        int nEP = 0;
        float rpAng[kMaxEP] = {0};
    };

    // OniaTree 읽기 도우미. 있는 branch 만 켜고 나머지는 끈다 (읽는 속도).
    // 없는 branch 는 0 으로 채워 copyVal 이 그대로 돌게 한다.
    struct OniaReader {
        std::vector<float> padL1Pt, padL1Eta, padL1Phi, padL1M;
        bool hasL1Pt = false, hasL1Eta = false, hasL1Phi = false, hasL1M = false;
        bool hasRun = false, hasHF = false, hasEP = false, hasMomId = false;

        // lean = true (데이터의 slim 출력): slim branch 와 조건에 쓰는 branch 만 읽는다 (디스크 읽기가 약 1/3 줄어든다).
        //        나머지 값은 0 으로 둔다 (slim 출력에는 쓰이지 않는다).
        template <class T>
        void bindReco(oniaTree& o, EventVars& ev, T* t, bool readEP, bool lean = false) {
            t->SetBranchStatus("*", 0);
            // ---- 항상 읽는 것: 사건 번호, 조건에 쓰는 값, slim branch
            bindBranch(t, "eventNb", &o.eventNb);
            hasRun = bindBranch(t, "runNb", &o.runNb);
            if (!hasRun) o.runNb = 0;
            if (!bindBranch(t, "LS", &o.LS)) o.LS = 0;
            bindBranch(t, "zVtx", &o.zVtx);
            if (!bindBranch(t, "HLTriggers", &o.HLTriggers)) o.HLTriggers = 0;
            bindBranch(t, "Reco_QQ_size", &o.Reco_QQ_size);
            bindBranch(t, "Reco_QQ_sign", &o.Reco_QQ_sign);
            bindBranch(t, "Reco_QQ_4mom_pt", &o.Reco_QQ_4mom_pt);
            bindBranch(t, "Reco_QQ_4mom_eta", &o.Reco_QQ_4mom_eta);
            bindBranch(t, "Reco_QQ_4mom_phi", &o.Reco_QQ_4mom_phi);
            bindBranch(t, "Reco_QQ_4mom_m", &o.Reco_QQ_4mom_m);
            bindBranch(t, "Reco_QQ_mupl_idx", &o.Reco_QQ_mupl_idx);
            bindBranch(t, "Reco_QQ_mumi_idx", &o.Reco_QQ_mumi_idx);
            bindBranch(t, "Reco_QQ_trig", &o.Reco_QQ_trig);
            bindBranch(t, "Reco_QQ_ctau", &o.Reco_QQ_ctau);
            bindBranch(t, "Reco_QQ_ctauErr", &o.Reco_QQ_ctauErr);
            bindBranch(t, "Reco_QQ_ctau3D", &o.Reco_QQ_ctau3D);
            bindBranch(t, "Reco_QQ_ctauErr3D", &o.Reco_QQ_ctauErr3D);
            bindBranch(t, "Reco_QQ_VtxProb", &o.Reco_QQ_VtxProb);
            bindBranch(t, "Reco_mu_size", &o.Reco_mu_size);
            bindBranch(t, "Reco_mu_SelectionType", &o.Reco_mu_SelectionType);
            bindBranch(t, "Reco_mu_4mom_pt", &o.Reco_mu_4mom_pt);
            bindBranch(t, "Reco_mu_4mom_eta", &o.Reco_mu_4mom_eta);
            bindBranch(t, "Reco_mu_4mom_phi", &o.Reco_mu_4mom_phi);
            bindBranch(t, "Reco_mu_4mom_m", &o.Reco_mu_4mom_m);
            bindBranch(t, "Reco_mu_trig", &o.Reco_mu_trig);
            bindBranch(t, "Reco_mu_nPixWMea", &o.Reco_mu_nPixWMea);
            bindBranch(t, "Reco_mu_nTrkWMea", &o.Reco_mu_nTrkWMea);
            bindBranch(t, "Reco_mu_dxy", &o.Reco_mu_dxy);
            bindBranch(t, "Reco_mu_dz", &o.Reco_mu_dz);
            // PbPb 사건 값
            bindBranch(t, "Centrality", &ev.Centrality);
            hasHF = bindBranch(t, "SumET_HF", &ev.SumET_HF);
            hasEP = readEP && bindBranch(t, "nEP", &ev.nEP) && bindBranch(t, "rpAng", &ev.rpAng);

            // ---- full 출력에만 쓰는 것: lean 이거나 branch 가 없으면 0
            o.nPV = 0;
            o.Ntracks = 0;
            if (!lean) {
                bindBranch(t, "nPV", &o.nPV);
                bindBranch(t, "Ntracks", &o.Ntracks);
                hasL1Pt = bindBranch(t, "Reco_mu_L1_4mom_pt", &o.Reco_mu_L1_4mom_pt);
                hasL1Eta = bindBranch(t, "Reco_mu_L1_4mom_eta", &o.Reco_mu_L1_4mom_eta);
                hasL1Phi = bindBranch(t, "Reco_mu_L1_4mom_phi", &o.Reco_mu_L1_4mom_phi);
                hasL1M = bindBranch(t, "Reco_mu_L1_4mom_m", &o.Reco_mu_L1_4mom_m);
            }
            if (!hasL1Pt) o.Reco_mu_L1_4mom_pt = &padL1Pt;
            if (!hasL1Eta) o.Reco_mu_L1_4mom_eta = &padL1Eta;
            if (!hasL1Phi) o.Reco_mu_L1_4mom_phi = &padL1Phi;
            if (!hasL1M) o.Reco_mu_L1_4mom_m = &padL1M;
#define SKIM_OPTIONAL(name) do { std::memset(o.name, 0, sizeof(o.name)); if (!lean) bindBranch(t, #name, &o.name); } while (0)
            SKIM_OPTIONAL(Reco_QQ_type);
            SKIM_OPTIONAL(Reco_QQ_cosAlpha);
            SKIM_OPTIONAL(Reco_QQ_cosAlpha3D);
            SKIM_OPTIONAL(Reco_QQ_dca);
            SKIM_OPTIONAL(Reco_QQ_MassErr);
            SKIM_OPTIONAL(Reco_mu_type);
            SKIM_OPTIONAL(Reco_mu_charge);
            SKIM_OPTIONAL(Reco_mu_candType);
            SKIM_OPTIONAL(Reco_mu_nPixValHits);
            SKIM_OPTIONAL(Reco_mu_nMuValHits);
            SKIM_OPTIONAL(Reco_mu_nTrkHits);
            SKIM_OPTIONAL(Reco_mu_segmentComp);
            SKIM_OPTIONAL(Reco_mu_kink);
            SKIM_OPTIONAL(Reco_mu_localChi2);
            SKIM_OPTIONAL(Reco_mu_validFraction);
            SKIM_OPTIONAL(Reco_mu_normChi2_bestTracker);
            SKIM_OPTIONAL(Reco_mu_normChi2_inner);
            SKIM_OPTIONAL(Reco_mu_normChi2_global);
            SKIM_OPTIONAL(Reco_mu_StationsMatched);
            SKIM_OPTIONAL(Reco_mu_dxyErr);
            SKIM_OPTIONAL(Reco_mu_dzErr);
            SKIM_OPTIONAL(Reco_mu_ptErr_inner);
#undef SKIM_OPTIONAL
        }

        template <class T>
        void bindGen(oniaTreeMC& o, T* t) {
            bindBranch(t, "Reco_QQ_whichGen", &o.Reco_QQ_whichGen);
            bindBranch(t, "Reco_mu_whichGen", &o.Reco_mu_whichGen);
            if (!bindBranch(t, "Gen_weight", &o.Gen_weight)) o.Gen_weight = 1.f;
            if (!bindBranch(t, "Gen_pthat", &o.Gen_pthat)) o.Gen_pthat = 0.f;
            bindBranch(t, "Gen_QQ_size", &o.Gen_QQ_size);
            bindBranch(t, "Gen_QQ_4mom_pt", &o.Gen_QQ_4mom_pt);
            bindBranch(t, "Gen_QQ_4mom_eta", &o.Gen_QQ_4mom_eta);
            bindBranch(t, "Gen_QQ_4mom_phi", &o.Gen_QQ_4mom_phi);
            bindBranch(t, "Gen_QQ_4mom_m", &o.Gen_QQ_4mom_m);
            bindBranch(t, "Gen_QQ_ctau", &o.Gen_QQ_ctau);
            bindBranch(t, "Gen_QQ_ctau3D", &o.Gen_QQ_ctau3D);
            bindBranch(t, "Gen_QQ_mupl_idx", &o.Gen_QQ_mupl_idx);
            bindBranch(t, "Gen_QQ_mumi_idx", &o.Gen_QQ_mumi_idx);
            bindBranch(t, "Gen_QQ_whichRec", &o.Gen_QQ_whichRec);
            hasMomId = bindBranch(t, "Gen_QQ_momId", &o.Gen_QQ_momId);   // PbPb 2023 MC 에는 없다 (0 으로 남는다)
            bindBranch(t, "Gen_mu_size", &o.Gen_mu_size);
            bindBranch(t, "Gen_mu_charge", &o.Gen_mu_charge);
            bindBranch(t, "Gen_mu_4mom_pt", &o.Gen_mu_4mom_pt);
            bindBranch(t, "Gen_mu_4mom_eta", &o.Gen_mu_4mom_eta);
            bindBranch(t, "Gen_mu_4mom_phi", &o.Gen_mu_4mom_phi);
            bindBranch(t, "Gen_mu_4mom_m", &o.Gen_mu_4mom_m);
            bindBranch(t, "Gen_mu_whichRec", &o.Gen_mu_whichRec);
        }

        // GetEntry 뒤마다 부른다: 없는 L1 벡터를 뮤온 수만큼 0 으로 채운다 (copyVal 이 번호로 읽는다)
        void afterGetEntry(const oniaTree& o) {
            const size_t n = o.Reco_mu_size > 0 ? o.Reco_mu_size : 0;
            if (!hasL1Pt) padL1Pt.assign(n, 0.f);
            if (!hasL1Eta) padL1Eta.assign(n, 0.f);
            if (!hasL1Phi) padL1Phi.assign(n, 0.f);
            if (!hasL1M) padL1M.assign(n, 0.f);
        }
    };

    // ================================================================ 쓰기: skimOnia (후보 하나가 한 줄)
    struct oniaTreeFlat{
        protected:
        public:

            // Basic variables
            unsigned int eventNb;
            unsigned int runNb;
            unsigned int LS;
            float zVtx;
            short nPV;
            short Ntracks;

            // Arrays with fixed or MAXCAND size
            unsigned int trigPrescale;
            ULong64_t HLTriggers;

            // Reco QQ variables
            short Reco_QQ_size;
            short Reco_QQ_idx;
            short Reco_QQ_type;
            short Reco_QQ_sign;
            float Reco_QQ_4mom_pt;
            float Reco_QQ_4mom_eta;
            float Reco_QQ_4mom_phi;
            float Reco_QQ_4mom_m;
            float Reco_QQ_4mom_y;
            unsigned long Reco_QQ_trig;
            float Reco_QQ_ctau;
            float Reco_QQ_ctauErr;
            float Reco_QQ_cosAlpha;
            float Reco_QQ_ctau3D;
            float Reco_QQ_ctauErr3D;
            float Reco_QQ_cosAlpha3D;
            float Reco_QQ_VtxProb;
            float Reco_QQ_dca;
            float Reco_QQ_MassErr;
            // TClonesArray *Reco_QQ_vtx;  // Using ROOT TClonesArray

            // Reco mu variables
            short Reco_mu_size;
            int Reco_mu_SelectionType_mupl;
            short Reco_mu_charge_mupl;
            float Reco_mu_4mom_pt_mupl;
            float Reco_mu_4mom_eta_mupl;
            float Reco_mu_4mom_phi_mupl;
            float Reco_mu_4mom_m_mupl;
            float Reco_mu_L1_4mom_pt_mupl;
            float Reco_mu_L1_4mom_eta_mupl;
            float Reco_mu_L1_4mom_phi_mupl;
            float Reco_mu_L1_4mom_m_mupl;
            unsigned long Reco_mu_trig_mupl;

            short Reco_mu_type_mumi;
            int Reco_mu_SelectionType_mumi;
            short Reco_mu_charge_mumi;
            float Reco_mu_4mom_pt_mumi;
            float Reco_mu_4mom_eta_mumi;
            float Reco_mu_4mom_phi_mumi;
            float Reco_mu_4mom_m_mumi;
            float Reco_mu_L1_4mom_pt_mumi;
            float Reco_mu_L1_4mom_eta_mumi;
            float Reco_mu_L1_4mom_phi_mumi;
            float Reco_mu_L1_4mom_m_mumi;
            unsigned long Reco_mu_trig_mumi;

            // Boolean variables
            int muonQuality_mupl;
            int muonQuality_mumi;
            float softMVAVal_mupl;
            float softMVAVal_mumi;
            // bool Reco_mu_InTightAcc;
            // bool Reco_mu_InLooseAcc;
            // bool Reco_mu_highPurity;
            // bool Reco_mu_TMOneStaTight;
            // bool Reco_mu_isPF;
            // bool Reco_mu_isTracker;
            // bool Reco_mu_isGlobal;
            // bool Reco_mu_isSoftCutBased;
            // float Reco_mu_softMvaRun3Value;
            // bool Reco_mu_isHybridSoft;
            // bool Reco_mu_isMediumCutBased;
            // bool Reco_mu_isTightCutBased;

            // Additional Reco mu variables
            short Reco_mu_candType_mupl;
            int Reco_mu_nPixValHits_mupl;
            int Reco_mu_nMuValHits_mupl;
            int Reco_mu_nTrkHits_mupl;
            float Reco_mu_segmentComp_mupl;
            float Reco_mu_kink_mupl;
            float Reco_mu_localChi2_mupl;
            float Reco_mu_validFraction_mupl;
            float Reco_mu_normChi2_inner_mupl;
            float Reco_mu_normChi2_bestTracker_mupl;
            float Reco_mu_normChi2_global_mupl;
            int Reco_mu_nPixWMea_mupl;
            int Reco_mu_nTrkWMea_mupl;
            int Reco_mu_StationsMatched_mupl;
            float Reco_mu_dxy_mupl;
            float Reco_mu_dxyErr_mupl;
            float Reco_mu_dz_mupl;
            float Reco_mu_dzErr_mupl;
            float Reco_mu_ptErr_inner_mupl;

            short Reco_mu_candType_mumi;
            int Reco_mu_nPixValHits_mumi;
            int Reco_mu_nMuValHits_mumi;
            int Reco_mu_nTrkHits_mumi;
            float Reco_mu_segmentComp_mumi;
            float Reco_mu_kink_mumi;
            float Reco_mu_localChi2_mumi;
            float Reco_mu_validFraction_mumi;
            float Reco_mu_normChi2_bestTracker_mumi;
            float Reco_mu_normChi2_inner_mumi;
            float Reco_mu_normChi2_global_mumi;
            int Reco_mu_nPixWMea_mumi;
            int Reco_mu_nTrkWMea_mumi;
            int Reco_mu_StationsMatched_mumi;
            float Reco_mu_dxy_mumi;
            float Reco_mu_dxyErr_mumi;
            float Reco_mu_dz_mumi;
            float Reco_mu_dzErr_mumi;
            float Reco_mu_ptErr_inner_mumi;
        template<class T>
        void setTree(T* t){
            t->Branch("eventNb", &eventNb);
            t->Branch("runNb", &runNb);
            t->Branch("LS", &LS);
            t->Branch("zVtx", &zVtx);
            t->Branch("nPV", &nPV);
            t->Branch("Ntracks", &Ntracks);
            t->Branch("trigPrescale", &trigPrescale);
            t->Branch("HLTriggers", &HLTriggers);
            t->Branch("Reco_QQ_size", &Reco_QQ_size);
            t->Branch("Reco_QQ_idx", &Reco_QQ_idx);
            t->Branch("Reco_QQ_type", &Reco_QQ_type);
            t->Branch("Reco_QQ_sign", &Reco_QQ_sign);
            t->Branch("Reco_QQ_4mom_pt", &Reco_QQ_4mom_pt);
            t->Branch("Reco_QQ_4mom_eta", &Reco_QQ_4mom_eta);
            t->Branch("Reco_QQ_4mom_phi", &Reco_QQ_4mom_phi);
            t->Branch("Reco_QQ_4mom_m", &Reco_QQ_4mom_m);
            t->Branch("Reco_QQ_4mom_y", &Reco_QQ_4mom_y);
            t->Branch("Reco_QQ_trig", &Reco_QQ_trig);
            t->Branch("Reco_QQ_ctau", &Reco_QQ_ctau);
            t->Branch("Reco_QQ_ctauErr", &Reco_QQ_ctauErr);
            t->Branch("Reco_QQ_cosAlpha", &Reco_QQ_cosAlpha);
            t->Branch("Reco_QQ_ctau3D", &Reco_QQ_ctau3D);
            t->Branch("Reco_QQ_ctauErr3D", &Reco_QQ_ctauErr3D);
            t->Branch("Reco_QQ_cosAlpha3D", &Reco_QQ_cosAlpha3D);
            t->Branch("Reco_QQ_VtxProb", &Reco_QQ_VtxProb);
            t->Branch("Reco_QQ_dca", &Reco_QQ_dca);
            t->Branch("Reco_QQ_MassErr", &Reco_QQ_MassErr);
            // t->Branch("Reco_QQ_vtx", &Reco_QQ_vtx);
            t->Branch("Reco_mu_size", &Reco_mu_size);
            t->Branch("Reco_mu_SelectionType_mupl", &Reco_mu_SelectionType_mupl);
            t->Branch("Reco_mu_charge_mupl", &Reco_mu_charge_mupl);
            t->Branch("Reco_mu_4mom_pt_mupl", &Reco_mu_4mom_pt_mupl);
            t->Branch("Reco_mu_4mom_eta_mupl", &Reco_mu_4mom_eta_mupl);
            t->Branch("Reco_mu_4mom_phi_mupl", &Reco_mu_4mom_phi_mupl);
            t->Branch("Reco_mu_4mom_m_mupl", &Reco_mu_4mom_m_mupl);
            t->Branch("Reco_mu_L1_4mom_pt_mupl", &Reco_mu_L1_4mom_pt_mupl);
            t->Branch("Reco_mu_L1_4mom_eta_mupl", &Reco_mu_L1_4mom_eta_mupl);
            t->Branch("Reco_mu_L1_4mom_phi_mupl", &Reco_mu_L1_4mom_phi_mupl);
            t->Branch("Reco_mu_L1_4mom_m_mupl", &Reco_mu_L1_4mom_m_mupl);
            t->Branch("Reco_mu_trig_mupl", &Reco_mu_trig_mupl);
            t->Branch("Reco_mu_candType_mupl", &Reco_mu_candType_mupl);
            t->Branch("Reco_mu_nPixValHits_mupl", &Reco_mu_nPixValHits_mupl);
            t->Branch("Reco_mu_nMuValHits_mupl", &Reco_mu_nMuValHits_mupl);
            t->Branch("Reco_mu_nTrkHits_mupl", &Reco_mu_nTrkHits_mupl);
            t->Branch("Reco_mu_segmentComp_mupl", &Reco_mu_segmentComp_mupl);
            t->Branch("Reco_mu_kink_mupl", &Reco_mu_kink_mupl);
            t->Branch("Reco_mu_localChi2_mupl", &Reco_mu_localChi2_mupl);
            t->Branch("Reco_mu_validFraction_mupl", &Reco_mu_validFraction_mupl);
            t->Branch("Reco_mu_normChi2_bestTracker_mupl", &Reco_mu_normChi2_bestTracker_mupl);
            t->Branch("Reco_mu_normChi2_inner_mupl", &Reco_mu_normChi2_inner_mupl);
            t->Branch("Reco_mu_normChi2_global_mupl", &Reco_mu_normChi2_global_mupl);
            t->Branch("Reco_mu_nPixWMea_mupl", &Reco_mu_nPixWMea_mupl);
            t->Branch("Reco_mu_nTrkWMea_mupl", &Reco_mu_nTrkWMea_mupl);
            t->Branch("Reco_mu_StationsMatched_mupl", &Reco_mu_StationsMatched_mupl);
            t->Branch("Reco_mu_dxy_mupl", &Reco_mu_dxy_mupl);
            t->Branch("Reco_mu_dxyErr_mupl", &Reco_mu_dxyErr_mupl);
            t->Branch("Reco_mu_dz_mupl", &Reco_mu_dz_mupl);
            t->Branch("Reco_mu_dzErr_mupl", &Reco_mu_dzErr_mupl);
            t->Branch("Reco_mu_ptErr_inner_mupl", &Reco_mu_ptErr_inner_mupl);

            t->Branch("Reco_mu_SelectionType_mumi", &Reco_mu_SelectionType_mumi);
            t->Branch("Reco_mu_charge_mumi", &Reco_mu_charge_mumi);
            t->Branch("Reco_mu_4mom_pt_mumi", &Reco_mu_4mom_pt_mumi);
            t->Branch("Reco_mu_4mom_eta_mumi", &Reco_mu_4mom_eta_mumi);
            t->Branch("Reco_mu_4mom_phi_mumi", &Reco_mu_4mom_phi_mumi);
            t->Branch("Reco_mu_4mom_m_mumi", &Reco_mu_4mom_m_mumi);
            t->Branch("Reco_mu_L1_4mom_pt_mumi", &Reco_mu_L1_4mom_pt_mumi);
            t->Branch("Reco_mu_L1_4mom_eta_mumi", &Reco_mu_L1_4mom_eta_mumi);
            t->Branch("Reco_mu_L1_4mom_phi_mumi", &Reco_mu_L1_4mom_phi_mumi);
            t->Branch("Reco_mu_L1_4mom_m_mumi", &Reco_mu_L1_4mom_m_mumi);
            t->Branch("Reco_mu_trig_mumi", &Reco_mu_trig_mumi);
            t->Branch("Reco_mu_candType_mumi", &Reco_mu_candType_mumi);
            t->Branch("Reco_mu_nPixValHits_mumi", &Reco_mu_nPixValHits_mumi);
            t->Branch("Reco_mu_nMuValHits_mumi", &Reco_mu_nMuValHits_mumi);
            t->Branch("Reco_mu_nTrkHits_mumi", &Reco_mu_nTrkHits_mumi);
            t->Branch("Reco_mu_segmentComp_mumi", &Reco_mu_segmentComp_mumi);
            t->Branch("Reco_mu_kink_mumi", &Reco_mu_kink_mumi);
            t->Branch("Reco_mu_localChi2_mumi", &Reco_mu_localChi2_mumi);
            t->Branch("Reco_mu_validFraction_mumi", &Reco_mu_validFraction_mumi);
            t->Branch("Reco_mu_normChi2_bestTracker_mumi", &Reco_mu_normChi2_bestTracker_mumi);
            t->Branch("Reco_mu_normChi2_inner_mumi", &Reco_mu_normChi2_inner_mumi);
            t->Branch("Reco_mu_normChi2_global_mumi", &Reco_mu_normChi2_global_mumi);
            t->Branch("Reco_mu_nPixWMea_mumi", &Reco_mu_nPixWMea_mumi);
            t->Branch("Reco_mu_nTrkWMea_mumi", &Reco_mu_nTrkWMea_mumi);
            t->Branch("Reco_mu_StationsMatched_mumi", &Reco_mu_StationsMatched_mumi);
            t->Branch("Reco_mu_dxy_mumi", &Reco_mu_dxy_mumi);
            t->Branch("Reco_mu_dxyErr_mumi", &Reco_mu_dxyErr_mumi);
            t->Branch("Reco_mu_dz_mumi", &Reco_mu_dz_mumi);
            t->Branch("Reco_mu_dzErr_mumi", &Reco_mu_dzErr_mumi);
            t->Branch("Reco_mu_ptErr_inner_mumi", &Reco_mu_ptErr_inner_mumi);
        };
        void copyVal(oniaTree& t, int iQQ){
            eventNb = t.eventNb;
            runNb = t.runNb;
            LS = t.LS;
            zVtx = t.zVtx;
            nPV = t.nPV;
            Ntracks = t.Ntracks;
            HLTriggers = t.HLTriggers;   // 원본 copyVal 은 채우지 않았다
            trigPrescale = 0;            // 쓰지 않는 칸 (branch 이름만 유지)

            Reco_QQ_size = t.Reco_QQ_size;
            Reco_QQ_idx = iQQ;
            Reco_QQ_type = t.Reco_QQ_type[iQQ];
            Reco_QQ_sign = t.Reco_QQ_sign[iQQ];
            Reco_QQ_4mom_pt = (*t.Reco_QQ_4mom_pt)[iQQ];
            Reco_QQ_4mom_eta = (*t.Reco_QQ_4mom_eta)[iQQ];
            Reco_QQ_4mom_phi = (*t.Reco_QQ_4mom_phi)[iQQ];
            Reco_QQ_4mom_m = (*t.Reco_QQ_4mom_m)[iQQ];
            Reco_QQ_4mom_y = rapidity(Reco_QQ_4mom_pt, Reco_QQ_4mom_eta, Reco_QQ_4mom_phi, Reco_QQ_4mom_m);
            Reco_QQ_trig = t.Reco_QQ_trig[iQQ];
            Reco_QQ_ctau = t.Reco_QQ_ctau[iQQ];
            Reco_QQ_ctauErr = t.Reco_QQ_ctauErr[iQQ];
            Reco_QQ_cosAlpha = t.Reco_QQ_cosAlpha[iQQ];
            Reco_QQ_ctau3D = t.Reco_QQ_ctau3D[iQQ];
            Reco_QQ_ctauErr3D = t.Reco_QQ_ctauErr3D[iQQ];
            Reco_QQ_cosAlpha3D = t.Reco_QQ_cosAlpha3D[iQQ];
            Reco_QQ_VtxProb = t.Reco_QQ_VtxProb[iQQ];
            Reco_QQ_dca = t.Reco_QQ_dca[iQQ];
            Reco_QQ_MassErr = t.Reco_QQ_MassErr[iQQ];

            short idxpl = t.Reco_QQ_mupl_idx[iQQ];
            short idxmi = t.Reco_QQ_mumi_idx[iQQ];

            Reco_mu_size = t.Reco_mu_size;
            Reco_mu_SelectionType_mupl = t.Reco_mu_SelectionType[idxpl];
            Reco_mu_charge_mupl = t.Reco_mu_charge[idxpl];
            Reco_mu_4mom_pt_mupl = (*t.Reco_mu_4mom_pt)[idxpl];
            Reco_mu_4mom_eta_mupl = (*t.Reco_mu_4mom_eta)[idxpl];
            Reco_mu_4mom_phi_mupl = (*t.Reco_mu_4mom_phi)[idxpl];
            Reco_mu_4mom_m_mupl = (*t.Reco_mu_4mom_m)[idxpl];
            Reco_mu_L1_4mom_pt_mupl = (*t.Reco_mu_L1_4mom_pt)[idxpl];
            Reco_mu_L1_4mom_eta_mupl = (*t.Reco_mu_L1_4mom_eta)[idxpl];
            Reco_mu_L1_4mom_phi_mupl = (*t.Reco_mu_L1_4mom_phi)[idxpl];
            Reco_mu_L1_4mom_m_mupl = (*t.Reco_mu_L1_4mom_m)[idxpl];
            Reco_mu_trig_mupl = t.Reco_mu_trig[idxpl];

            Reco_mu_candType_mupl = t.Reco_mu_candType[idxpl];
            Reco_mu_nPixValHits_mupl = t.Reco_mu_nPixValHits[idxpl];
            Reco_mu_nMuValHits_mupl = t.Reco_mu_nMuValHits[idxpl];
            Reco_mu_nTrkHits_mupl = t.Reco_mu_nTrkHits[idxpl];
            Reco_mu_segmentComp_mupl = t.Reco_mu_segmentComp[idxpl];
            Reco_mu_kink_mupl = t.Reco_mu_kink[idxpl];
            Reco_mu_localChi2_mupl = t.Reco_mu_localChi2[idxpl];
            Reco_mu_validFraction_mupl = t.Reco_mu_validFraction[idxpl];
            Reco_mu_normChi2_bestTracker_mupl = t.Reco_mu_normChi2_bestTracker[idxpl];
            Reco_mu_normChi2_inner_mupl = t.Reco_mu_normChi2_inner[idxpl];
            Reco_mu_normChi2_global_mupl = t.Reco_mu_normChi2_global[idxpl];
            Reco_mu_nPixWMea_mupl = t.Reco_mu_nPixWMea[idxpl];
            Reco_mu_nTrkWMea_mupl = t.Reco_mu_nTrkWMea[idxpl];
            Reco_mu_StationsMatched_mupl = t.Reco_mu_StationsMatched[idxpl];
            Reco_mu_dxy_mupl = t.Reco_mu_dxy[idxpl];
            Reco_mu_dxyErr_mupl = t.Reco_mu_dxyErr[idxpl];
            Reco_mu_dz_mupl = t.Reco_mu_dz[idxpl];
            Reco_mu_dzErr_mupl = t.Reco_mu_dzErr[idxpl];
            Reco_mu_ptErr_inner_mupl = t.Reco_mu_ptErr_inner[idxpl];

            Reco_mu_type_mumi = t.Reco_mu_type[idxmi];
            Reco_mu_SelectionType_mumi = t.Reco_mu_SelectionType[idxmi];
            Reco_mu_charge_mumi = t.Reco_mu_charge[idxmi];
            Reco_mu_4mom_pt_mumi = (*t.Reco_mu_4mom_pt)[idxmi];
            Reco_mu_4mom_eta_mumi = (*t.Reco_mu_4mom_eta)[idxmi];
            Reco_mu_4mom_phi_mumi = (*t.Reco_mu_4mom_phi)[idxmi];
            Reco_mu_4mom_m_mumi = (*t.Reco_mu_4mom_m)[idxmi];
            Reco_mu_L1_4mom_pt_mumi = (*t.Reco_mu_L1_4mom_pt)[idxmi];
            Reco_mu_L1_4mom_eta_mumi = (*t.Reco_mu_L1_4mom_eta)[idxmi];
            Reco_mu_L1_4mom_phi_mumi = (*t.Reco_mu_L1_4mom_phi)[idxmi];
            Reco_mu_L1_4mom_m_mumi = (*t.Reco_mu_L1_4mom_m)[idxmi];
            Reco_mu_trig_mumi = t.Reco_mu_trig[idxmi];

            Reco_mu_candType_mumi = t.Reco_mu_candType[idxmi];
            Reco_mu_nPixValHits_mumi = t.Reco_mu_nPixValHits[idxmi];
            Reco_mu_nMuValHits_mumi = t.Reco_mu_nMuValHits[idxmi];
            Reco_mu_nTrkHits_mumi = t.Reco_mu_nTrkHits[idxmi];
            Reco_mu_segmentComp_mumi = t.Reco_mu_segmentComp[idxmi];
            Reco_mu_kink_mumi = t.Reco_mu_kink[idxmi];
            Reco_mu_localChi2_mumi = t.Reco_mu_localChi2[idxmi];
            Reco_mu_validFraction_mumi = t.Reco_mu_validFraction[idxmi];
            Reco_mu_normChi2_bestTracker_mumi = t.Reco_mu_normChi2_bestTracker[idxmi];
            Reco_mu_normChi2_inner_mumi = t.Reco_mu_normChi2_inner[idxmi];
            Reco_mu_normChi2_global_mumi = t.Reco_mu_normChi2_global[idxmi];
            Reco_mu_nPixWMea_mumi = t.Reco_mu_nPixWMea[idxmi];
            Reco_mu_nTrkWMea_mumi = t.Reco_mu_nTrkWMea[idxmi];
            Reco_mu_StationsMatched_mumi = t.Reco_mu_StationsMatched[idxmi];
            Reco_mu_dxy_mumi = t.Reco_mu_dxy[idxmi];
            Reco_mu_dxyErr_mumi = t.Reco_mu_dxyErr[idxmi];
            Reco_mu_dz_mumi = t.Reco_mu_dz[idxmi];
            Reco_mu_dzErr_mumi = t.Reco_mu_dzErr[idxmi];
            Reco_mu_ptErr_inner_mumi = t.Reco_mu_ptErr_inner[idxmi];

            return;
        }
    };

    struct oniaTreeFlatMCReco : virtual public oniaTreeFlat{
            short Reco_QQ_whichGen;
            short Reco_mupl_whichGen;
            short Reco_mumi_whichGen;
            float Gen_weight;
            float Gen_pthat;
            short Gen_QQ_size;
            float Gen_QQ_4mom_pt;
            float Gen_QQ_4mom_eta;
            float Gen_QQ_4mom_phi;
            float Gen_QQ_4mom_m;
            float Gen_QQ_ctau;
            float Gen_QQ_ctau3D;
            short Gen_QQ_mupl_idx;
            short Gen_QQ_mumi_idx;
            short Gen_QQ_whichRec;
            int Gen_QQ_momId = 0;
            short Gen_mu_size;
            short Gen_mupl_charge;
            float Gen_mupl_4mom_pt;
            float Gen_mupl_4mom_eta;
            float Gen_mupl_4mom_phi;
            float Gen_mupl_4mom_m;
            short Gen_mupl_whichRec;

            short Gen_mumi_charge;
            float Gen_mumi_4mom_pt;
            float Gen_mumi_4mom_eta;
            float Gen_mumi_4mom_phi;
            float Gen_mumi_4mom_m;
            short Gen_mumi_whichRec;

        template<class T>
        void setTree(T* t){
            oniaTreeFlat::setTree(t);
            t->Branch("Reco_QQ_whichGen", &Reco_QQ_whichGen);
            t->Branch("Reco_mupl_whichGen", &Reco_mupl_whichGen);
            t->Branch("Reco_mumi_whichGen", &Reco_mumi_whichGen);
            t->Branch("Gen_weight", &Gen_weight);
            t->Branch("Gen_pthat", &Gen_pthat);
            t->Branch("Gen_QQ_size", &Gen_QQ_size);
            t->Branch("Gen_QQ_4mom_pt", &Gen_QQ_4mom_pt);
            t->Branch("Gen_QQ_4mom_eta", &Gen_QQ_4mom_eta);
            t->Branch("Gen_QQ_4mom_phi", &Gen_QQ_4mom_phi);
            t->Branch("Gen_QQ_4mom_m", &Gen_QQ_4mom_m);
            t->Branch("Gen_QQ_ctau", &Gen_QQ_ctau);
            t->Branch("Gen_QQ_ctau3D", &Gen_QQ_ctau3D);
            t->Branch("Gen_QQ_mupl_idx", &Gen_QQ_mupl_idx);
            t->Branch("Gen_QQ_mumi_idx", &Gen_QQ_mumi_idx);
            t->Branch("Gen_QQ_whichRec", &Gen_QQ_whichRec);
            t->Branch("Gen_QQ_momId", &Gen_QQ_momId);
            t->Branch("Gen_mu_size", &Gen_mu_size);
            t->Branch("Gen_mumi_charge", &Gen_mumi_charge);
            t->Branch("Gen_mumi_4mom_pt", &Gen_mumi_4mom_pt);
            t->Branch("Gen_mumi_4mom_eta", &Gen_mumi_4mom_eta);
            t->Branch("Gen_mumi_4mom_phi", &Gen_mumi_4mom_phi);
            t->Branch("Gen_mumi_4mom_m", &Gen_mumi_4mom_m);
            t->Branch("Gen_mumi_whichRec", &Gen_mumi_whichRec);

            t->Branch("Gen_mupl_4mom_pt", &Gen_mupl_4mom_pt);
            t->Branch("Gen_mupl_4mom_eta", &Gen_mupl_4mom_eta);
            t->Branch("Gen_mupl_4mom_phi", &Gen_mupl_4mom_phi);
            t->Branch("Gen_mupl_4mom_m", &Gen_mupl_4mom_m);
            t->Branch("Gen_mupl_whichRec", &Gen_mupl_whichRec);
        };
        void copyVal(oniaTreeMC& t, int iQQ){
            oniaTreeFlat::copyVal(t, iQQ);

            short iQQGen = t.Reco_QQ_whichGen[iQQ];
            short idxpl = t.Reco_QQ_mupl_idx[iQQ];
            short idxmi = t.Reco_QQ_mumi_idx[iQQ];
            Reco_QQ_whichGen = iQQGen;
            Reco_mupl_whichGen = t.Reco_mu_whichGen[idxpl];   // 원본은 reco 뮤온 번호를 넣었다 (고침)
            Reco_mumi_whichGen = t.Reco_mu_whichGen[idxmi];
            Gen_weight = t.Gen_weight;
            Gen_pthat = t.Gen_pthat;
            Gen_QQ_size = t.Gen_QQ_size;
            if(iQQGen >= 0){
                Gen_QQ_4mom_pt = (*t.Gen_QQ_4mom_pt)[iQQGen];
                Gen_QQ_4mom_eta = (*t.Gen_QQ_4mom_eta)[iQQGen];
                Gen_QQ_4mom_phi = (*t.Gen_QQ_4mom_phi)[iQQGen];
                Gen_QQ_4mom_m = (*t.Gen_QQ_4mom_m)[iQQGen];
                Gen_QQ_ctau = t.Gen_QQ_ctau[iQQGen];
                Gen_QQ_ctau3D = t.Gen_QQ_ctau3D[iQQGen];
                Gen_QQ_mupl_idx = t.Gen_QQ_mupl_idx[iQQGen];
                Gen_QQ_mumi_idx = t.Gen_QQ_mumi_idx[iQQGen];
                Gen_QQ_whichRec = t.Gen_QQ_whichRec[iQQGen];
                Gen_QQ_momId = t.Gen_QQ_momId[iQQGen];
                Gen_mu_size = t.Gen_mu_size;
                Gen_mupl_charge = t.Gen_mu_charge[Gen_QQ_mupl_idx];
                Gen_mupl_4mom_pt = (*t.Gen_mu_4mom_pt)[Gen_QQ_mupl_idx];
                Gen_mupl_4mom_eta = (*t.Gen_mu_4mom_eta)[Gen_QQ_mupl_idx];
                Gen_mupl_4mom_phi = (*t.Gen_mu_4mom_phi)[Gen_QQ_mupl_idx];
                Gen_mupl_4mom_m = (*t.Gen_mu_4mom_m)[Gen_QQ_mupl_idx];
                Gen_mupl_whichRec = t.Gen_mu_whichRec[Gen_QQ_mupl_idx];

                Gen_mumi_charge = t.Gen_mu_charge[Gen_QQ_mumi_idx];
                Gen_mumi_4mom_pt = (*t.Gen_mu_4mom_pt)[Gen_QQ_mumi_idx];
                Gen_mumi_4mom_eta = (*t.Gen_mu_4mom_eta)[Gen_QQ_mumi_idx];
                Gen_mumi_4mom_phi = (*t.Gen_mu_4mom_phi)[Gen_QQ_mumi_idx];
                Gen_mumi_4mom_m = (*t.Gen_mu_4mom_m)[Gen_QQ_mumi_idx];
                Gen_mumi_whichRec = t.Gen_mu_whichRec[Gen_QQ_mumi_idx];
            }
            else{
                Gen_QQ_4mom_pt = 0;
                Gen_QQ_4mom_eta = 0;
                Gen_QQ_4mom_phi = 0;
                Gen_QQ_4mom_m = 0;
                Gen_QQ_ctau = 0;
                Gen_QQ_ctau3D = 0;
                Gen_QQ_mupl_idx = 0;
                Gen_QQ_mumi_idx = 0;
                Gen_QQ_whichRec = 0;
                Gen_QQ_momId = 0;
                Gen_mu_size = 0;
                Gen_mupl_charge = 0;
                Gen_mupl_4mom_pt = 0;
                Gen_mupl_4mom_eta = 0;
                Gen_mupl_4mom_phi = 0;
                Gen_mupl_4mom_m = 0;
                Gen_mupl_whichRec = 0;

                Gen_mumi_charge = 0;
                Gen_mumi_4mom_pt = 0;
                Gen_mumi_4mom_eta = 0;
                Gen_mumi_4mom_phi = 0;
                Gen_mumi_4mom_m = 0;
                Gen_mumi_whichRec = 0;
            };

        };
    };

    struct oniaTreeFlatMCGen{
            float Gen_weight;
            float Gen_pthat;
            short Gen_QQ_size;
            float Gen_QQ_4mom_pt;
            float Gen_QQ_4mom_eta;
            float Gen_QQ_4mom_phi;
            float Gen_QQ_4mom_m;
            float Gen_QQ_ctau;
            float Gen_QQ_ctau3D;
            short Gen_QQ_mupl_idx;
            short Gen_QQ_mumi_idx;
            short Gen_QQ_whichRec;
            int Gen_QQ_momId = 0;
            short Gen_mu_size;
            short Gen_mupl_charge;
            float Gen_mupl_4mom_pt;
            float Gen_mupl_4mom_eta;
            float Gen_mupl_4mom_phi;
            float Gen_mupl_4mom_m;
            short Gen_mupl_whichRec;

            short Gen_mumi_charge;
            float Gen_mumi_4mom_pt;
            float Gen_mumi_4mom_eta;
            float Gen_mumi_4mom_phi;
            float Gen_mumi_4mom_m;
            short Gen_mumi_whichRec;

        template<class T>
        void setTree(T* t){
            t->Branch("Gen_weight", &Gen_weight);
            t->Branch("Gen_pthat", &Gen_pthat);
            t->Branch("Gen_QQ_size", &Gen_QQ_size);
            t->Branch("Gen_QQ_4mom_pt", &Gen_QQ_4mom_pt);
            t->Branch("Gen_QQ_4mom_eta", &Gen_QQ_4mom_eta);
            t->Branch("Gen_QQ_4mom_phi", &Gen_QQ_4mom_phi);
            t->Branch("Gen_QQ_4mom_m", &Gen_QQ_4mom_m);
            t->Branch("Gen_QQ_ctau", &Gen_QQ_ctau);
            t->Branch("Gen_QQ_ctau3D", &Gen_QQ_ctau3D);
            t->Branch("Gen_QQ_mupl_idx", &Gen_QQ_mupl_idx);
            t->Branch("Gen_QQ_mumi_idx", &Gen_QQ_mumi_idx);
            t->Branch("Gen_QQ_whichRec", &Gen_QQ_whichRec);
            t->Branch("Gen_QQ_momId", &Gen_QQ_momId);
            t->Branch("Gen_mu_size", &Gen_mu_size);
            t->Branch("Gen_mumi_charge", &Gen_mumi_charge);
            t->Branch("Gen_mumi_4mom_pt", &Gen_mumi_4mom_pt);
            t->Branch("Gen_mumi_4mom_eta", &Gen_mumi_4mom_eta);
            t->Branch("Gen_mumi_4mom_phi", &Gen_mumi_4mom_phi);
            t->Branch("Gen_mumi_4mom_m", &Gen_mumi_4mom_m);
            t->Branch("Gen_mumi_whichRec", &Gen_mumi_whichRec);

            t->Branch("Gen_mupl_charge", &Gen_mupl_charge);
            t->Branch("Gen_mupl_4mom_pt", &Gen_mupl_4mom_pt);
            t->Branch("Gen_mupl_4mom_eta", &Gen_mupl_4mom_eta);
            t->Branch("Gen_mupl_4mom_phi", &Gen_mupl_4mom_phi);
            t->Branch("Gen_mupl_4mom_m", &Gen_mupl_4mom_m);
            t->Branch("Gen_mupl_whichRec", &Gen_mupl_whichRec);
        };
        void copyVal(oniaTreeMC& t, int iQQGen){
            Gen_weight = t.Gen_weight;
            Gen_pthat = t.Gen_pthat;
            Gen_QQ_size = t.Gen_QQ_size;
            Gen_QQ_4mom_pt = (*t.Gen_QQ_4mom_pt)[iQQGen];
            Gen_QQ_4mom_eta = (*t.Gen_QQ_4mom_eta)[iQQGen];
            Gen_QQ_4mom_phi = (*t.Gen_QQ_4mom_phi)[iQQGen];
            Gen_QQ_4mom_m = (*t.Gen_QQ_4mom_m)[iQQGen];
            Gen_QQ_ctau = t.Gen_QQ_ctau[iQQGen];
            Gen_QQ_ctau3D = t.Gen_QQ_ctau3D[iQQGen];
            Gen_QQ_mupl_idx = t.Gen_QQ_mupl_idx[iQQGen];
            Gen_QQ_mumi_idx = t.Gen_QQ_mumi_idx[iQQGen];
            Gen_QQ_whichRec = t.Gen_QQ_whichRec[iQQGen];
            Gen_QQ_momId = t.Gen_QQ_momId[iQQGen];
            Gen_mu_size = t.Gen_mu_size;
            Gen_mupl_charge = t.Gen_mu_charge[Gen_QQ_mupl_idx];
            Gen_mupl_4mom_pt = (*t.Gen_mu_4mom_pt)[Gen_QQ_mupl_idx];
            Gen_mupl_4mom_eta = (*t.Gen_mu_4mom_eta)[Gen_QQ_mupl_idx];
            Gen_mupl_4mom_phi = (*t.Gen_mu_4mom_phi)[Gen_QQ_mupl_idx];
            Gen_mupl_4mom_m = (*t.Gen_mu_4mom_m)[Gen_QQ_mupl_idx];
            Gen_mupl_whichRec = t.Gen_mu_whichRec[Gen_QQ_mupl_idx];

            Gen_mumi_charge = t.Gen_mu_charge[Gen_QQ_mumi_idx];
            Gen_mumi_4mom_pt = (*t.Gen_mu_4mom_pt)[Gen_QQ_mumi_idx];
            Gen_mumi_4mom_eta = (*t.Gen_mu_4mom_eta)[Gen_QQ_mumi_idx];
            Gen_mumi_4mom_phi = (*t.Gen_mu_4mom_phi)[Gen_QQ_mumi_idx];
            Gen_mumi_4mom_m = (*t.Gen_mu_4mom_m)[Gen_QQ_mumi_idx];
            Gen_mumi_whichRec = t.Gen_mu_whichRec[Gen_QQ_mumi_idx];
        };
    };

    // ================================================================ PbPb 추가 branch
    // skimOnia (과 MC 의 skimOniaGen) 에 덧붙인다.
    struct EventExtra {
        int Centrality = -1;   // OniaTree 의 값 (비교용)
        int hiBin = -1;        // 표로 다시 계산한 값 (데이터: Nominal, MC: HYDJET 표)
        int hiBinUp = -1;      // 데이터: SysUp 표
        int hiBinDown = -1;    // 데이터: SysDown 표
        float SumET_HF = -1.f;
        float Ncoll = 1.f;     // MC
        float weight = 1.f;    // MC: Ncoll(hiBin) x Gen_weight,  데이터: 1

        template <class T>
        void setTree(T* t, bool isMC) {
            t->Branch("Centrality", &Centrality, "Centrality/I");
            t->Branch("hiBin", &hiBin, "hiBin/I");
            if (!isMC) {
                t->Branch("hiBinUp", &hiBinUp, "hiBinUp/I");
                t->Branch("hiBinDown", &hiBinDown, "hiBinDown/I");
            }
            t->Branch("SumET_HF", &SumET_HF, "SumET_HF/F");
            if (isMC) t->Branch("Ncoll", &Ncoll, "Ncoll/F");
            t->Branch("weight", &weight, "weight/F");
        }

        void setEvent(const EventVars& ev, bool isMC) {
            Centrality = ev.Centrality;
            SumET_HF = ev.SumET_HF;
            if (isMC) {
                hiBin = hiBinUp = hiBinDown = Cent2023::hiBin(ev.SumET_HF, Cent2023::kMC);
            } else {
                hiBin = Cent2023::hiBin(ev.SumET_HF, Cent2023::kNominal);
                hiBinUp = Cent2023::hiBin(ev.SumET_HF, Cent2023::kSysUp);
                hiBinDown = Cent2023::hiBin(ev.SumET_HF, Cent2023::kSysDown);
            }
        }
    };

    // ================================================================ slim branch 묶음 (BRANCHES = slim)
    // 데이터 스킴용: 뒤 단계 (mother dataset, fit) 가 읽는 branch 만. PbPb 는 34 개, pp 는 hiBin 3 개가 빠진 31 개.
    template <class T>
    void setSlimTree(T* t, oniaTreeFlat& f, EventExtra& e, bool isPbPb) {
        t->Branch("runNb", &f.runNb);
        t->Branch("LS", &f.LS);
        t->Branch("eventNb", &f.eventNb);
        t->Branch("zVtx", &f.zVtx);
        t->Branch("HLTriggers", &f.HLTriggers);
        t->Branch("Reco_QQ_4mom_m", &f.Reco_QQ_4mom_m);
        t->Branch("Reco_QQ_4mom_pt", &f.Reco_QQ_4mom_pt);
        t->Branch("Reco_QQ_4mom_y", &f.Reco_QQ_4mom_y);
        t->Branch("Reco_QQ_4mom_phi", &f.Reco_QQ_4mom_phi);
        t->Branch("Reco_QQ_ctau", &f.Reco_QQ_ctau);
        t->Branch("Reco_QQ_ctauErr", &f.Reco_QQ_ctauErr);
        t->Branch("Reco_QQ_sign", &f.Reco_QQ_sign);
        t->Branch("Reco_QQ_VtxProb", &f.Reco_QQ_VtxProb);
        t->Branch("Reco_QQ_trig", &f.Reco_QQ_trig);
        t->Branch("Reco_mu_trig_mupl", &f.Reco_mu_trig_mupl);
        t->Branch("Reco_mu_trig_mumi", &f.Reco_mu_trig_mumi);
        t->Branch("Reco_mu_SelectionType_mupl", &f.Reco_mu_SelectionType_mupl);
        t->Branch("Reco_mu_SelectionType_mumi", &f.Reco_mu_SelectionType_mumi);
        t->Branch("Reco_mu_4mom_pt_mupl", &f.Reco_mu_4mom_pt_mupl);
        t->Branch("Reco_mu_4mom_pt_mumi", &f.Reco_mu_4mom_pt_mumi);
        t->Branch("Reco_mu_4mom_eta_mupl", &f.Reco_mu_4mom_eta_mupl);
        t->Branch("Reco_mu_4mom_eta_mumi", &f.Reco_mu_4mom_eta_mumi);
        t->Branch("Reco_mu_nTrkWMea_mupl", &f.Reco_mu_nTrkWMea_mupl);
        t->Branch("Reco_mu_nTrkWMea_mumi", &f.Reco_mu_nTrkWMea_mumi);
        t->Branch("Reco_mu_nPixWMea_mupl", &f.Reco_mu_nPixWMea_mupl);
        t->Branch("Reco_mu_nPixWMea_mumi", &f.Reco_mu_nPixWMea_mumi);
        t->Branch("Reco_mu_dxy_mupl", &f.Reco_mu_dxy_mupl);
        t->Branch("Reco_mu_dxy_mumi", &f.Reco_mu_dxy_mumi);
        t->Branch("Reco_mu_dz_mupl", &f.Reco_mu_dz_mupl);
        t->Branch("Reco_mu_dz_mumi", &f.Reco_mu_dz_mumi);
        if (isPbPb) {
            t->Branch("hiBin", &e.hiBin, "hiBin/I");
            t->Branch("hiBinUp", &e.hiBinUp, "hiBinUp/I");
            t->Branch("hiBinDown", &e.hiBinDown, "hiBinDown/I");
        }
        t->Branch("weight", &e.weight, "weight/F");   // 데이터는 1 (MC 스킴과 같은 이름)
    }

    // ================================================================ polarization branch (POLARIZATION = 1)
    //   cosHX, phiHX, cosCS, phiCS : mu+ 의 각도 (skimOnia: reco 뮤온, skimOniaGen: gen 뮤온)
    //   EP_INDEX <  0 : nEP, rpAng[nEP]  (OniaTree 의 event plane 각 전체, PbPb 만)
    //   EP_INDEX >= 0 : epAngle = rpAng[EP_INDEX], cosEP
    struct PolExtra {
        static constexpr int kMaxEP = EventVars::kMaxEP;
        int epIndex = -1;
        bool hasEP = false;
        float cosHX = 0.f, phiHX = 0.f, cosCS = 0.f, phiCS = 0.f;
        int nEP = 0;
        float rpAng[kMaxEP] = {0};
        float epAngle = -999.f, cosEP = -999.f;

        template <class T>
        void setTree(T* t) {
            t->Branch("cosHX", &cosHX, "cosHX/F");
            t->Branch("phiHX", &phiHX, "phiHX/F");
            t->Branch("cosCS", &cosCS, "cosCS/F");
            t->Branch("phiCS", &phiCS, "phiCS/F");
            if (!hasEP) return;
            if (epIndex < 0) {
                t->Branch("nEP", &nEP, "nEP/I");
                t->Branch("rpAng", rpAng, "rpAng[nEP]/F");
            } else {
                t->Branch("epAngle", &epAngle, "epAngle/F");
                t->Branch("cosEP", &cosEP, "cosEP/F");
            }
        }

        void setEvent(const EventVars& ev) {
            nEP = hasEP ? std::min(ev.nEP, kMaxEP) : 0;
            for (int i = 0; i < nEP; ++i) rpAng[i] = ev.rpAng[i];
            epAngle = (epIndex >= 0 && epIndex < nEP) ? rpAng[epIndex] : -999.f;
        }
    };

    // mu+ 방향을 helicity (HX), Collins-Soper (CS) 틀에서 본 각. y 축 = 생성 평면의 법선 (beam1 x beam2),
    // x = y x z.  cosEP = mu+ 방향을 event plane 의 법선 (-sin psi, cos psi, 0) 에 투영한 값.
    inline void polarizationAngles(double qqPt, double qqEta, double qqPhi, double qqM,
                                   double muPt, double muEta, double muPhi, double muM, PolExtra& p) {
        constexpr double kBeamEnergy = 5360. / 2.;   // GeV, sqrt(s_NN) = 5.36 TeV
        TLorentzVector qq, mu;
        qq.SetPtEtaPhiM(qqPt, qqEta, qqPhi, qqM);
        mu.SetPtEtaPhiM(muPt, muEta, muPhi, muM);
        const TVector3 boost = -qq.BoostVector();
        TLorentzVector b1(0., 0., kBeamEnergy, kBeamEnergy), b2(0., 0., -kBeamEnergy, kBeamEnergy);
        b1.Boost(boost);
        b2.Boost(boost);
        mu.Boost(boost);
        const TVector3 b1u = b1.Vect().Unit(), b2u = b2.Vect().Unit(), muu = mu.Vect().Unit();
        const TVector3 yAxis = b1u.Cross(b2u).Unit();
        const TVector3 zHX = qq.Vect().Unit(), xHX = yAxis.Cross(zHX).Unit();
        p.cosHX = muu.Dot(zHX);
        p.phiHX = std::atan2(muu.Dot(yAxis), muu.Dot(xHX));
        const TVector3 zCS = (b1u - b2u).Unit(), xCS = yAxis.Cross(zCS).Unit();
        p.cosCS = muu.Dot(zCS);
        p.phiCS = std::atan2(muu.Dot(yAxis), muu.Dot(xCS));
        const double ep = p.epAngle;     // double 로 계산한다 (기존 매크로와 같은 값)
        p.cosEP = (ep > -900.) ? muu.Dot(TVector3(-std::sin(ep), std::cos(ep), 0.)) : -999.f;
    }

}  // namespace DataFormat

#endif
