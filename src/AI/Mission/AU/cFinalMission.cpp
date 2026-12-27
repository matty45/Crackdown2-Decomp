// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cFinalMission.h"
#include "AI/cMissionCriticalPropSpawnPoint.h"
#include "AI/cBreachHole.h"
#include "GameManagement/cFinalMissionBarrier.h"
#include "PLAYER/cPlayer.h"
#include "unknown/cLaunchPadLocation.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "Network/SNetGlobalData.h"

namespace AI
{
    const Fun_Runtime::cClass *cFinalMission::ms_pcFinalMissionClass = &cFinalMission::StaticCreateClass();

    cFinalMission::cFinalMission() {}

    const Fun_Runtime::cClass &cFinalMission::RetClass() const
    {
        return *ms_pcFinalMissionClass;
    }

    const char *cFinalMission::RetClassName() const
    {
        return "cFinalMission";
    }

    bool cFinalMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcFinalMissionClass->IsA(c);
    }

    void cFinalMission::OnChildMissionCompleted(AI::cMission *)
    {
        ++m_nNumChildMissionsCompleted;
    }

    RWS::CAttributeHandler *cFinalMission::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cFinalMission();
    }

    static RWS::CClassFactory::CRegistrar cFinalMissionRegistrar(
        "cFinalMission", cFinalMission::MakeNew, 0xC50, false);

    Fun_Runtime::cClass &cFinalMission::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cFinalMissionClass = new Fun_Runtime::cClass(0x2A1FD, "cFinalMission", 0xC50);
        return *cFinalMissionClass;
    }

    // CD2 0x82F89330: runtime mission inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cFinalMissioncMissionInheritRegistrar(
        AI::cFinalMission::StaticCreateClass(), AI::cMission::StaticCreateClass());

    void cFinalMission::InitReplication()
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

        if (m_pCore1Spawnpoint)
            m_pCore1Spawnpoint->InitReplication();
        if (m_pCore2Spawnpoint)
            m_pCore2Spawnpoint->InitReplication();
        if (m_pCore3Spawnpoint)
            m_pCore3Spawnpoint->InitReplication();
    }

    void cFinalMission::TermReplication()
    {
        if (m_pCore3Spawnpoint)
            m_pCore3Spawnpoint->TermReplication();
        if (m_pCore2Spawnpoint)
            m_pCore2Spawnpoint->TermReplication();
        if (m_pCore1Spawnpoint)
            m_pCore1Spawnpoint->TermReplication();

        m_nNodeID = 0xFF;
        SetReplicatedObjectID(0xFFFFFFFF);
        TermReplicatedClass();
        SetNetRole(eNR_None);
    }

    unsigned int cFinalMission::GetMaxReplicatedFields() const
    {
        return eRF_BreachHoleStatesN + m_nNumBreachStateFields;
    }

    void cFinalMission::ReplicateInitialFields()
    {
        cMission::ReplicateInitialFields();
        int nLastField = m_nNumBreachStateFields - 1;
        int nLastFieldCount = m_vReplicationList.size() - nLastField * 10;
        for (int i = 0; i < nLastField; ++i)
        {
            if (m_nBreachHoleStates[i] == 0)
                SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, i + eRF_BreachHoleStatesN);
            g_pActiveReplicationClass->_AllocateUInt32Bits(m_nBreachHoleStates[i], i + eRF_BreachHoleStatesN, 30,
                sReplicatedField::WriteReliable);
        }
        if (m_nBreachHoleStates[nLastField] == 0)
            SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, nLastField + eRF_BreachHoleStatesN);
        g_pActiveReplicationClass->_AllocateUInt32Bits(m_nBreachHoleStates[nLastField], nLastField + eRF_BreachHoleStatesN,
            nLastFieldCount * 3, sReplicatedField::WriteReliable);
    }

    void cFinalMission::OnEnterGlobalMissionState(etGlobalMissionState nState)
    {
        switch (nState)
        {
        case eGMS_Complete:
            if (m_pCore1ContainmentZone)
                m_pCore1ContainmentZone->TermTriggerZone();
            if (m_pCore2ContainmentZone)
                m_pCore2ContainmentZone->TermTriggerZone();
            if (m_pCore3ContainmentZone)
                m_pCore3ContainmentZone->TermTriggerZone();
            break;
        case eGMS_Incomplete:
            if (m_pCore1ContainmentZone)
                m_pCore1ContainmentZone->InitTriggerZone();
            if (m_pCore2ContainmentZone)
                m_pCore2ContainmentZone->InitTriggerZone();
            if (m_pCore3ContainmentZone)
                m_pCore3ContainmentZone->InitTriggerZone();
            break;
        }
    }

    void cFinalMission::Load(SaveGame::cLoadStream *pStream)
    {
        cMission::Load(pStream);
    }

    void cFinalMission::Save(SaveGame::cSaveStream *pStream)
    {
        cMission::Save(pStream);
    }

    void cFinalMission::GetSaveStateForMissionState(unsigned char &nGlobalMissionState, unsigned char &nMissionState)
    {
        switch (nMissionState)
        {
        default:
            nGlobalMissionState = m_eGlobalMissionState;
            nMissionState = m_eMissionState;
            break;
        case eFMS_Ready:
        case eFMS_Charging1:
        case eFMS_Charging2:
        case eFMS_Charging3:
        case eFMS_Collapse:
        case eFMS_Detonate:
        case eFMS_Complete:
        case eFMS_Failed:
        case eFMS_Resetting:
            nMissionState = eFMS_Ready;
            break;
        case eFMS_Blocked:
            nMissionState = eFMS_Blocked;
            break;
        }
    }

    cMissionCriticalPropSpawnPoint *cFinalMission::LinkToCore(RWS::RWSGUID guid)
    {
        cMissionCriticalPropSpawnPoint *pSpawnPoint =
            Editor::cGUIDLinker<cMissionCriticalPropSpawnPoint>::LinkToObject(guid);
        if (pSpawnPoint)
            pSpawnPoint->SetMission(this);
        return pSpawnPoint;
    }

    void cFinalMission::ActivateBreachHoleList(Fun_Runtime::cPointerList<cBreachHole *> *pBreachList)
    {
        if (IsAuthority())
        {
            for (Fun_Runtime::cListNode *pNode = pBreachList->begin(); pNode != pBreachList->end();
                 pNode = pNode->m_pNext)
            {
                cBreachHole *pBreachHole = static_cast<cBreachHole *>(pNode->m_pValue);
                cBreachHole::eBreachHoleState eState = pBreachHole->RetBreachState();
                if (eState == cBreachHole::eBHS_Inactive || eState == cBreachHole::eBHS_Closing || eState == cBreachHole::eBHS_Closed ||
                    eState == cBreachHole::eBHS_Standby)
                    pBreachHole->ChangeState(cBreachHole::eBHS_Opening);
            }
        }
    }

    void cFinalMission::DeactivateBreachHoleList(Fun_Runtime::cPointerList<cBreachHole *> *pBreachList)
    {
        if (IsAuthority())
        {
            for (Fun_Runtime::cListNode *pNode = pBreachList->begin(); pNode != pBreachList->end();
                 pNode = pNode->m_pNext)
            {
                cBreachHole *pBreachHole = static_cast<cBreachHole *>(pNode->m_pValue);
                if (pBreachHole->RetBreachState() != cBreachHole::eBHS_Closed)
                    pBreachHole->SetBreachHoleState(cBreachHole::eBHS_Closed);
            }
        }
    }

    void cFinalMission::ResetBreachHoleList(Fun_Runtime::cPointerList<cBreachHole *> *pBreachList)
    {
        for (Fun_Runtime::cListNode *pNode = pBreachList->begin(); pNode != pBreachList->end();
             pNode = pNode->m_pNext)
        {
            static_cast<cBreachHole *>(pNode->m_pValue)->TryKillAllSpawned();
            static_cast<cBreachHole *>(pNode->m_pValue)->Reset();
        }
    }

    void cFinalMission::DeactivateJumpPads(Fun_Runtime::cPointerList<unknown::cLaunchPadLocation *> *pJumpPadList)
    {
        if (m_bJumpPadsActive)
        {
            if (pJumpPadList)
            {
                Fun_Runtime::cListNode *pEnd = pJumpPadList->end();
                for (Fun_Runtime::cListNode *pNode = pJumpPadList->begin(); pNode != pEnd;
                     pNode = pNode->m_pNext)
                {
                    static_cast<unknown::cLaunchPadLocation *>(pNode->m_pValue)->RetLaunchPad()->Deactivate();
                }
            }
            m_bJumpPadsActive = false;
        }
    }

    void cFinalMission::HandleGUIDList(const RWS::RWSGUIDList *pSourceList,
        Fun_Runtime::cPointerList<cBreachHole *> *pDestList)
    {
        unsigned int nCount = pSourceList->Num();
        for (unsigned int i = 0; i < nCount; ++i)
        {
            RWS::RWSGUID guid = pSourceList->GetGUID(i);
            cBreachHole *pEntity = Editor::cGUIDLinker<cBreachHole>::LinkToObject(guid);
            if (pEntity)
                pDestList->push_back(pEntity);
        }
    }

    bool cFinalMission::ArePrerequisitesComplete() const
    {
        return m_eMissionState != eFMS_Blocked;
    }

    bool cFinalMission::IsLocalPlayerNearby() const
    {
        if (PLAYER::cPlayer::g_pLocalPlayer && m_pBarrier)
        {
            if (m_pBarrier->SphereTest(PLAYER::cPlayer::g_pLocalPlayer))
                return true;
        }
        return false;
    }

    bool cFinalMission::IsPlayerAtCore(cMissionActivationCylinder *pTestCylinder, CHARACTER::cCharacter *pCharacter)
    {
        if (!pTestCylinder || pCharacter != 0)
            return false;
        return pTestCylinder->IsInTriggerZone(0) && m_bLocalPlayerLockedInMission;
    }
}
