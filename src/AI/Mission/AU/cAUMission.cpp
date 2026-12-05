// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Prop/cProp.h"
#include "AI/cAUMission.h"
#include "AI/cMissionCriticalPropSpawnPoint.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"

namespace AI
{
    const Fun_Runtime::cClass *cAUMission::ms_pcAUMissionClass = &cAUMission::StaticCreateClass();

    cAUMission::cAUMission() {}

    const Fun_Runtime::cClass &cAUMission::RetClass() const
    {
        return *ms_pcAUMissionClass;
    }

    const char *cAUMission::RetClassName() const
    {
        return "cAUMission";
    }

    bool cAUMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAUMissionClass->IsA(c);
    }

    RWS::CAttributeHandler *cAUMission::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAUMission();
    }
}

static RWS::CClassFactory::CRegistrar cAUMissionRegistrar(
    "cAUMission", AI::cAUMission::MakeNew, 0x5F0, false);

namespace AI
{
    Fun_Runtime::cClass &cAUMission::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAUMissionClass = new Fun_Runtime::cClass(0x205C2, "cAUMission", 0x5F0);
        return *cAUMissionClass;
    }

    // CD2 0x82F88418: runtime mission inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAUMissioncMissionInheritRegistrar(
        AI::cAUMission::StaticCreateClass(), AI::cMission::StaticCreateClass());

    void cAUMission::HandlePadGUID(RWS::RWSGUID guid, cMissionCriticalPropSpawnPoint **ppSpawnPoint)
    {
        cMissionCriticalPropSpawnPoint *pSpawnPoint =
            Editor::cGUIDLinker<cMissionCriticalPropSpawnPoint>::LinkToObject(guid);
        if (pSpawnPoint)
        {
            pSpawnPoint->SetOwningMission(this);
            *ppSpawnPoint = pSpawnPoint;
        }
    }

    void cAUMission::Activate()
    {
        cMission::Activate();
        SetAssociatedZonesEnabled(true);
    }

    void cAUMission::Deactivate()
    {
        cMission::Deactivate();
    }

    void cAUMission::OnMissionCriticalPropUsed(cMissionCriticalPropSpawnPoint *pSpawnPoint, unsigned char nNodeID)
    {
        unsigned char nNextState = m_eMissionState;
        if (!IsAuthority())
            return;
        switch (m_eMissionState)
        {
        case eAUMS_UnpluggedOpen:
            if (pSpawnPoint == m_pUnpluggedUnitSpawn)
            {
                m_pUnpluggedUnitSpawn->OrPropState(2);
                SetMissionState(eAUMS_UnpluggedClosing, true);
            }
            break;
        case eAUMS_UnpluggedClosing:
        case eAUMS_UnpluggedClosed:
        case eAUMS_Pending_Unconfigured:
            break;
        case eAUMS_Unconfigured:
            if (pSpawnPoint == m_pPad1Spawn || pSpawnPoint == m_pPad2Spawn ||
                pSpawnPoint == m_pPad3Spawn || pSpawnPoint == m_pPad4Spawn)
            {
                m_nConfiguringPlayers |= 1 << nNodeID;
                SetMissionState(eAUMS_Configuring1x, true);
            }
            break;
        case eAUMS_ConfiguringPaused:
            nNextState = eAUMS_Configuring0x;
            // Fall through: a paused configuration resumes at the first configuring state.
        case eAUMS_Configuring0x:
        case eAUMS_Configuring1x:
        case eAUMS_Configuring2x:
        case eAUMS_Configuring3x:
            if (pSpawnPoint == m_pPad1Spawn || pSpawnPoint == m_pPad2Spawn ||
                pSpawnPoint == m_pPad3Spawn || pSpawnPoint == m_pPad4Spawn)
            {
                if (!(m_nConfiguringPlayers & (1 << nNodeID)))
                {
                    m_nConfiguringPlayers |= 1 << nNodeID;
                    SetMissionState(nNextState + 1, true);
                }
            }
            break;
        }
    }

    void cAUMission::OnMissionCriticalPropDetached(cMissionCriticalPropSpawnPoint *pSpawnPoint)
    {
        if (pSpawnPoint == m_pUnpluggedUnitSpawn)
        {
            Prop::cProp *pUnit = static_cast<Prop::cProp *>(m_pUnpluggedUnitSpawn->RetSpawnedObject());
            if (pUnit && pUnit->RetMotionType() == Prop::eMT_FIXEDUNTILBROKEN)
                pUnit->Breakoff(false);
            if (IsAuthority())
                m_pUnpluggedUnitSpawn->OrPropState(4);
        }
    }

    void cAUMission::Load(SaveGame::cLoadStream *pStream)
    {
        cMission::Load(pStream);
        unsigned char nBlockerDestroyed = 0;
        pStream->Read(&nBlockerDestroyed, 1);
        if (nBlockerDestroyed == 1 && !m_bBlockerDestroyed && m_pBlockerSpawn &&
            !m_pBlockerSpawn->RetSpawnedObject())
            OnMissionCriticalPropDestroyed(m_pBlockerSpawn);
    }

    void cAUMission::Save(SaveGame::cSaveStream *pStream)
    {
        cMission::Save(pStream);
        pStream->WriteBool(m_bBlockerDestroyed);
    }

    void cAUMission::OnEnterGlobalMissionState(etGlobalMissionState nState)
    {
        if (nState == eGMS_Complete && !Ext_8264FA50(this))
        {
            GameManagement::cEntityManager *pEntityManager = Ext_82760628();
            Ext_8275CAB0(pEntityManager, this);
        }
    }

    void cAUMission::GetSaveStateForMissionState(unsigned char &nGlobalMissionState, unsigned char &nMissionState)
    {
        switch (nMissionState)
        {
        case eAUMS_UnpluggedOpen:
        case eAUMS_UnpluggedClosing:
            nMissionState = eAUMS_UnpluggedOpen;
            break;
        case eAUMS_UnpluggedClosed:
            nMissionState = eAUMS_UnpluggedClosed;
            break;
        case eAUMS_Unconfigured:
        case eAUMS_ConfiguringPaused:
        case eAUMS_Configuring0x:
        case eAUMS_Configuring1x:
        case eAUMS_Configuring2x:
        case eAUMS_Configuring3x:
        case eAUMS_Configuring4x:
            nMissionState = eAUMS_Unconfigured;
            break;
        case eAUMS_Blocked:
            nMissionState = eAUMS_Blocked;
            break;
        case eAUMS_Complete:
            nMissionState = eAUMS_Complete;
            break;
        default:
            nGlobalMissionState = m_eGlobalMissionState;
            nMissionState = m_eMissionState;
            break;
        }
    }

    void cAUMission::ResetMission()
    {
        if (IsAuthority())
        {
            if (m_pBlockerSpawn)
            {
                m_bBlockerDestroyed = false;
                m_bBlockedIntroducedToLocalPlayer = false;
            }
            SetMissionState(eAUMS_Unconfigured, true);
        }
        else
        {
            // CD2 0x822E2110 request id 17: the client asks the authority to reset the AU.
            Ext_822E2110(this, 0x11);
        }
    }

    bool cAUMission::IsLocalPlayerOnAnyPad() const
    {
        return m_bLocalPlayerOnPad;
    }
}
