// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cCellStrongholdMission.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "PLAYER/cPlayer.h"
#include "rws/time.h"
#include "AI/cGameDirectionManager.h"

namespace AI
{
    const Fun_Runtime::cClass *cCellStrongholdMission::ms_pcCellStrongholdMissionClass = &cCellStrongholdMission::StaticCreateClass();

    const Fun_Runtime::cClass &cCellStrongholdMission::RetClass() const
    {
        return *ms_pcCellStrongholdMissionClass;
    }

    const char *cCellStrongholdMission::RetClassName() const
    {
        return "cCellStrongholdMission";
    }

    bool cCellStrongholdMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCellStrongholdMissionClass->IsA(c);
    }

    RWS::CAttributeHandler *cCellStrongholdMission::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cCellStrongholdMission;
    }

    static RWS::CClassFactory::CRegistrar cCellStrongholdMissionRegistrar(
        "cCellStrongholdMission", cCellStrongholdMission::MakeNew, 0x410, false);

    Fun_Runtime::cClass &cCellStrongholdMission::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cCellStrongholdMissionClass = new Fun_Runtime::cClass(0x1D97C, "cCellStrongholdMission", 0x410);
        return *cCellStrongholdMissionClass;
    }

    // CD2 0x82F8A870: runtime mission inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cCellStrongholdMissioncMissionInheritRegistrar(
        AI::cCellStrongholdMission::StaticCreateClass(), AI::cMission::StaticCreateClass());

    void cCellStrongholdMission::Activate()
    {
        m_eMissionState = eCSMS_Inactive;
        cMission::Activate();
    }

    void cCellStrongholdMission::TickUpdate(float dT)
    {
        TickSquadSwitch(dT);
        if (IsAuthority())
            Update();
        const CHARACTER::cCharacter *pCharacter = PLAYER::RetLocalPlayerCharacter();
        if (m_eMissionState < eCSMS_Complete && m_pContainmentZone && m_pContainmentZone->IsInTriggerZone(pCharacter)
            && cGameDirectionManager::ms_pGameDirectionManager)
            cGameDirectionManager::ms_pGameDirectionManager->SetCurrentCSMission(this);
    }

    void cCellStrongholdMission::Update()
    {
        if (m_eMissionState == eCSMS_Complete)
            return;

        switch (m_eMissionState)
        {
        case eCSMS_Inactive:
            if (m_pContainmentZone && m_pContainmentZone->RetNumContainedPlayers() != 0)
                SetMissionState(eCSMS_Within, true);
            break;
        case eCSMS_Within:
        {
            bool bComplete = true;
            for (cMission **it = m_vMissions.begin(); it != m_vMissions.end(); ++it)
            {
                if (!(*it)->IsComplete())
                {
                    bComplete = false;
                    break;
                }
            }
            if (m_pContainmentZone && m_pContainmentZone->RetNumContainedPlayers() == 0)
            {
                if (m_fCurrResetTime < m_fResetTimer)
                    m_fCurrResetTime += RWS::Time::RetDeltaTimeSecs();
                if (m_fCurrResetTime >= m_fResetTimer)
                {
                    m_fCurrResetTime = 0.0f;
                    SetMissionState(eCSMS_Inactive, true);
                }
            }
            else
                m_fCurrResetTime = 0.0f;
            if (bComplete)
                SetMissionState(eCSMS_Complete, true);
            break;
        }
        }
    }

    void cCellStrongholdMission::OnLeaveGlobalMissionState(etGlobalMissionState nState)
    {
        if (nState == eGMS_Incomplete)
        {
            if (m_pContainmentZone)
                m_pContainmentZone->TermTriggerZone();
        }
    }

    bool cCellStrongholdMission::IsLocalPlayerNearby() const
    {
        if (m_pContainmentZone)
        {
            const CHARACTER::cCharacter *pCharacter = PLAYER::RetLocalPlayerCharacter();
            if (pCharacter)
                return m_pContainmentZone->IsInTriggerZone(pCharacter);
        }
        return false;
    }
}
