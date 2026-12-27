// AI/Mission/cTacticalObjective.cpp: RuffKing's Libraries/Shared/AI/Mission/cTacticalObjective.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "rws/classfactory.h"
#include "AI/cHeliDropPoint.h"
#include "AI/cTacticalObjective.h"
#include "AI/cDocksMission.h"
#include "AI/cCellStrongholdMission.h"
#include "cd2/memory.h"
#include "Network/SNetGlobalData.h"
#include "AI/cGameDirectionManager.h"
#include "GameManagement/cGameModeArena.h"
#include "UI/HUD/Components/MissionHUD.h"
#include "AI/cMissionManager.h"
#include "network/SBitStream.h"
#include "AI/Squad.h"

namespace AI
{
    static RWS::CClassFactory::CRegistrar cHeliDropPointRegistrar(
        "cHeliDropPoint", cHeliDropPoint::MakeNew, 0x80, false);

    const Fun_Runtime::cClass &cHeliDropPoint::RetClass() const
    {
        return *ms_pcHeliDropPointClass;
    }

    bool cHeliDropPoint::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHeliDropPointClass->IsA(c);
    }

    RWS::CAttributeHandler *cHeliDropPoint::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHeliDropPoint(packet);
    }

    const char *cHeliDropPoint::RetClassName() const
    {
        return "cHeliDropPoint";
    }

    bool cTacticalObjective::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcTacticalObjectiveClass->IsA(c);
    }

    RWS::CAttributeHandler *cTacticalObjective::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cTacticalObjective;
    }

    const char *cTacticalObjective::RetClassName() const
    {
        return "cTacticalObjective";
    }

    void cTacticalObjective::Destruct()
    {
        this->~cTacticalObjective();
    }

    bool cTacticalObjective::IsComplete() const
    {
        return m_eMissionState >= eTOS_Complete;
    }

    bool cTacticalObjective::HasBackupBeenCalled() const
    {
        return m_eMissionState >= eTOS_Backup;
    }

    void cHeliDropPoint::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        HandleSystemCommands(packet);
        if (packet.IsInstanceCreationPacket())
            m_EventHandler.Register(this, packet.GetInstanceId());
    }

    Fun_Runtime::cClass &cTacticalObjective::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTacticalObjectiveClass = new Fun_Runtime::cClass(0x9F3D5, "cTacticalObjective", 0x530);
        return *cTacticalObjectiveClass;
    }

    const Fun_Runtime::cClass *cTacticalObjective::ms_pcTacticalObjectiveClass = &cTacticalObjective::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cTacticalObjectivecMissionInheritRegistrar(
        cTacticalObjective::StaticCreateClass(), cMission::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cTacticalObjectiveRegistrar(
        "cTacticalObjective", cTacticalObjective::MakeNew, 0x530, false);

    void cTacticalObjective::InitReplication()
    {
        if (Network::IsHost())
        {
            m_nNodeID = Network::RetLocalNodeID();
            SetReplicatedObjectID(RetMissionID());
            InitReplicatedClass(this, false);
            SetNetRole(eNR_Authority);
        }
        else
            SetNetRole(eNR_DumbProxy);
    }

    void cTacticalObjective::TermReplication()
    {
        m_nNodeID = 0xFF;
        SetReplicatedObjectID(0xFFFFFFFF);
        TermReplicatedClass();
        SetNetRole(eNR_None);
    }

    void cTacticalObjective::ReplicateInitialFields()
    {
        cMission::ReplicateInitialFields();
        cReplicatedClass *pRep = g_pActiveReplicationClass;
        pRep->_AllocateUInt16(m_nInitialNumCell, 4, sReplicatedField::WriteReliable);
        pRep->_AllocateUInt32(m_nHeliID, 5, sReplicatedField::WriteReliable);
    }

    void cTacticalObjective::ReplicateFields()
    {
        cMission::ReplicateFields();
        unsigned short nInitialNumCell = m_nInitialNumCell;
        unsigned int nHeliID = m_nHeliID;
        bool bInitialNumCell = ReplicateUInt16(&nInitialNumCell, 4);
        bool bHeliID = ReplicateUInt32(&nHeliID, 5);
        if (m_iReadWrite == 199)
        {
            if (bInitialNumCell)
                m_nInitialNumCell = nInitialNumCell;
            if (bHeliID)
                m_nHeliID = nHeliID;
        }
    }

    void cTacticalObjective::OnLeaveGlobalMissionState(etGlobalMissionState nState)
    {
        if (nState == eGMS_Incomplete)
        {
            if (m_pActivationZone)
                m_pActivationZone->Hide();
            if (m_pContainmentZone)
                m_pContainmentZone->TermTriggerZone();
        }
    }

    void cTacticalObjective::GetSaveStateForMissionState(unsigned char &nGlobalMissionState, unsigned char &nMissionState)
    {
        switch (nMissionState)
        {
        case eTOS_Inactive:
        case eTOS_InTO:
        case eTOS_Backup:
            nMissionState = eTOS_Inactive;
            break;
        case eTOS_AwaitingDrop:
        case eTOS_DropCameraCut:
        case eTOS_Complete:
            nMissionState = eTOS_Complete;
            break;
        default:
            nGlobalMissionState = m_eGlobalMissionState;
            nMissionState = m_eMissionState;
            break;
        }
    }

    void cTacticalObjective::EnableSpawnItems(eDrivingLevel eLevel)
    {
        if (eLevel == m_eCurrentLevel)
            return;
        if (eLevel != eNumLevels)
        {
            const tSquadSpawnPointList::iterator itEnd = m_lLevelBasedSquads[eLevel].end();
            for (tSquadSpawnPointList::iterator it = m_lLevelBasedSquads[eLevel].begin(); it != itEnd; ++it)
                (*it)->SetSpawnPointDisabledByMission();
        }
        m_eCurrentLevel = eLevel;
        if (eLevel != eNumLevels)
        {
            const tSquadSpawnPointList::iterator itEnd = m_lLevelBasedSquads[eLevel].end();
            for (tSquadSpawnPointList::iterator it = m_lLevelBasedSquads[eLevel].begin(); it != itEnd; ++it)
                (*it)->SetSpawnPointEnabledByMission();
        }
    }

    void cTacticalObjective::EnableCriticalInitialSquads(bool bEnable)
    {
        for (tSquadSpawnPointList::iterator it = m_lCriticalGuySquads.begin(); it != m_lCriticalGuySquads.end(); ++it)
        {
            if (bEnable)
            {
                if (!(*it)->RetBlockInitialSpawn())
                {
                    (*it)->SetSpawnPointEnabledByMission();
                    if ((*it)->RetSpawnedSquad())
                        (*it)->RetSpawnedSquad()->ReGenerateSpawnList();
                }
            }
            else if (!(*it)->RetBlockInitialSpawn())
                (*it)->SetSpawnPointDisabledByMission();
        }
    }

    void cTacticalObjective::OnTransitionMissionState(unsigned char nMissionState)
    {
        if (m_eMissionState == eTOS_Complete && nMissionState == eTOS_Inactive)
        {
            if (cGameDirectionManager::ms_pGameDirectionManager)
                cGameDirectionManager::ms_pGameDirectionManager->HandleStateCommand(0xC, 0);
            SetGlobalMissionState(eGMS_Incomplete, true);
        }
        m_eMissionState = nMissionState;
    }

    void cTacticalObjective::NotifyDeliveryStart(int nHeliID)
    {
        if (m_eMissionState != eTOS_DropCameraCut)
        {
            m_nHeliID = nHeliID;
            SetMissionState(eTOS_DropCameraCut, true);
        }
    }

    void cTacticalObjective::NotifyDeliveryDrop(bool bSuccess)
    {
        if (m_eMissionState == eTOS_DropCameraCut)
        {
            if (!bSuccess)
            {
                ResetMission();
                return;
            }
            if (++m_nNumDrops >= m_vHeliDropPoints.size())
            {
                SetMissionState(eTOS_Complete, true);
                m_nNumDrops = 0;
            }
        }
    }

    void cTacticalObjective::NotifyDeliveryFinish(bool)
    {
        if (m_eMissionState != eTOS_Complete)
        {
            if (++m_nNumDrops >= m_vHeliDropPoints.size())
            {
                m_nNumDrops = 0;
                SetMissionState(eTOS_Complete, true);
            }
        }
    }

    bool cTacticalObjective::IsPlayerInContainmentZone()
    {
        CHARACTER::cCharacter *pCharacter = PLAYER::RetLocalPlayerCharacter();
        if (pCharacter && m_pContainmentZone)
            return m_pContainmentZone->IsInTriggerZone(pCharacter) != 0;
        return false;
    }

    bool squad_respawn_lt(const cSquadRespawnData &pA, const cSquadRespawnData &pB)
    {
        if (pA.m_fNextRespawnTime < pB.m_fNextRespawnTime)
            return true;
        return false;
    }

    inline void cTacticalObjective::ShowTOResetHUD()
    {
        if (!m_bResetFlag)
        {
            // The reset text's string ID (CD2 passes the constant).
            UI::HUD::MissionStatusHUD::ShowMissionStatusHUD(false,
                GameManagement::RetLocStringManager()->GetString(m_nLocNameID),
                GameManagement::RetLocStringManager()->GetString(0x7B7FE91C), false, false);
        }
        else
        {
            m_bCompletionFlag = false;
            m_bResetFlag = false;
        }
    }

    void cTacticalObjective::NetReceiveTOMessageFromClient(SBitStream &stream, unsigned char)
    {
        unsigned short nMissionID = static_cast<unsigned short>(stream.ReadUInt32(16));
        unsigned char nNumSquads = static_cast<unsigned char>(stream.ReadUInt32(5));
        if (nNumSquads != 0)
        {
            cMissionBase *pMission = cMissionManager::ms_pMissionManager->RetMission(nMissionID);
            cTacticalObjective *pTOMission =
                pMission && pMission->IsA(*ms_pcTacticalObjectiveClass) ? static_cast<cTacticalObjective *>(pMission) : 0;
            if (pTOMission)
            {
                for (unsigned char i = 0; i < nNumSquads; ++i)
                {
                    SquadNetData_t data;
                    unsigned char nSquadIdx = static_cast<unsigned char>(stream.ReadUInt32(5));
                    data.m_fNextRespawnTime = static_cast<float>(stream.ReadUInt32(10));
                    data.m_nNextRespawnCount = static_cast<unsigned char>(stream.ReadUInt32(8));
                    data.m_nFreeAISlotCount = static_cast<unsigned char>(stream.ReadUInt32(8));
                    data.m_nActiveAICount = static_cast<unsigned char>(stream.ReadUInt32(8));
                    pTOMission->NotifySquadDataReceived(nSquadIdx, data);
                }
            }
        }
    }

    void cTacticalObjective::ResetMission()
    {
        SetMissionState(eTOS_Inactive, true);
        ShowTOResetHUD();
    }

    bool cTacticalObjective::IsLocalPlayerNearby() const
    {
        return IsLocalPlayerInsideInner();
    }

    bool cTacticalObjective::IsParentMissionComplete() const
    {
        if (!HasParentMission())
            return false;
        if (m_pParentMission->IsA(*cDocksMission::ms_pcDocksMissionClass) && HasParentMission())
            return static_cast<cDocksMission *>(m_pParentMission)->NumAssociatedMissionsComplete() == 2;
        if (HasParentMission() && m_pParentMission->IsA(*cCellStrongholdMission::ms_pcCellStrongholdMissionClass) && HasParentMission())
        {
            cCellStrongholdMission *pStronghold = static_cast<cCellStrongholdMission *>(m_pParentMission);
            unsigned int nTotal = pStronghold->RetTotalNumTO();
            unsigned int nCompleted = pStronghold->RetNumCompletedTO();
            // CD2's equality emits subf with the total on the left; the reversed operands give that order.
            return nCompleted == nTotal;
        }
        return false;
    }

    unsigned int cTacticalObjective::RetNumTotalParentMissionObjectives() const
    {
        if (!HasParentMission())
            return 0;
        if (m_pParentMission->IsA(*cDocksMission::ms_pcDocksMissionClass) && HasParentMission())
            return 2;
        if (HasParentMission() && m_pParentMission->IsA(*cCellStrongholdMission::ms_pcCellStrongholdMissionClass) && HasParentMission())
            return static_cast<cCellStrongholdMission *>(m_pParentMission)->RetTotalNumTO();
        return 0;
    }

    bool cHeliCallZone::CanCall()
    {
        return m_eUserControlState == eOn && !m_bHasCalled && CanLocalPlayerCall();
    }
}
