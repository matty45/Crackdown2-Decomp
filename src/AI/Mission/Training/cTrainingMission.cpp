// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cTrainingMission.h"
#include "AI/cMissionManager.h"
#include "AI/cMissionTier.h"
#include "rws/classfactory.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"

namespace AI
{
    cTrainingMission *cTrainingMission::ms_pInstance;
    const Fun_Runtime::cClass *cTrainingMission::ms_pcTrainingMissionClass = &cTrainingMission::StaticCreateClass();

    cTrainingMission::cTrainingMission() {}

    const Fun_Runtime::cClass &cTrainingMission::RetClass() const
    {
        return *ms_pcTrainingMissionClass;
    }

    const char *cTrainingMission::RetClassName() const
    {
        return "cTrainingMission";
    }

    bool cTrainingMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcTrainingMissionClass->IsA(c);
    }

    RWS::CAttributeHandler *cTrainingMission::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cTrainingMission();
    }

    void cTrainingMission::Destruct()
    {
        this->~cTrainingMission();
    }

    void cTrainingMission::Activate()
    {
        cMission::Activate();
        // No state yet; RuffKing passes the same 0xFF.
        SetMissionState(0xFF, true);
    }

    void cTrainingMission::Deactivate()
    {
        cMission::Deactivate();
        StopMission();
    }

    void cTrainingMission::OnMissionUnlocked()
    {
        StartMission();
    }

    void cTrainingMission::OnLeaveGlobalMissionState(etGlobalMissionState nState)
    {
        if (nState == eGMS_Incomplete)
            StopMission();
    }

    void cTrainingMission::Load(SaveGame::cLoadStream *pStream)
    {
        unsigned char nGlobalMissionState = eGMS_Invalid;
        if (pStream->ReadUInt8InRange0To3(nGlobalMissionState) && IsAuthority())
            SetGlobalMissionState((etGlobalMissionState)nGlobalMissionState, false);
    }

    void cTrainingMission::Save(SaveGame::cSaveStream *pStream)
    {
        pStream->WriteUInt8((unsigned char)m_eGlobalMissionState);
    }

    void cTrainingMission::GetSaveStateForMissionState(unsigned char &, unsigned char &saveState)
    {
        saveState = 0;
    }

    bool cTrainingMission::IsInTraining()
    {
        return ms_pInstance && ms_pInstance->IsInCurrentTier();
    }
}

static RWS::CClassFactory::CRegistrar cTrainingMissionRegistrar(
    "cTrainingMission", AI::cTrainingMission::MakeNew, 0x9D0, false);
