// AI/Mission/cMission.cpp: RuffKing's Libraries/Shared/AI/Mission/cMission.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cMission.h"
#include "AI/cMissionManager.h"
#include "AI/cMissionCriticalPropSpawnPoint.h"
#include "GameManagement/cGameModeArena.h"
#include "SaveGame/SaveGame.h"
#include "cd2/memory.h"
#include "AI/cSecondaryObjectivesInfo.h"
#include "rws/time.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"
#include "fun_runtime/heap.h"
#include "fun_runtime/allocator_impl.h"
#include "fun_runtime/pointer_list.h"
#include "UI/HUD/Components/EnvMarkers.h"
#include "UI/Map.h"
#include <xtl.h>
#include "network/NetP2P.h"
#include "AI/Squad.h"

namespace AI
{
    // Out-of-line helpers with no recovered name; named by their CD2 address.
    void Ext_82F032D8(cSystemCommandIterator *pIter, const RWS::CAttributePacket *pPacket, unsigned int nCommands);
    cSystemCommandNode *Ext_82F03018(cSystemCommandIterator *pIter);
    unsigned int Ext_82B2B700(cSystemCommandNode *pCommand);
    void Ext_82F02FD8(cSystemCommandIterator *pIter);

    RWS::CAttributeHandler *cSecondaryObjectivesInfo::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cSecondaryObjectivesInfo;
    }

    const char *cSecondaryObjectivesInfo::RetClassName() const
    {
        return "cSecondaryObjectivesInfo";
    }

    const Fun_Runtime::cClass &cMission::RetClass() const
    {
        return *ms_pcMissionClass;
    }

    bool cMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcMissionClass->IsA(c);
    }

    RWS::CAttributeHandler *cMission::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cMission;
    }

    const char *cMission::RetClassName() const
    {
        return "cMission";
    }

    void cSecondaryObjectivesInfo::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        HandleSystemCommands(attr);
        for (RWS::CAttributeCommandIterator it(attr, "cSecondaryObjectivesInfo"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Obj1:
                m_Objectives[0] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj2:
                m_Objectives[1] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj3:
                m_Objectives[2] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj4:
                m_Objectives[3] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj5:
                m_Objectives[4] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj6:
                m_Objectives[5] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj7:
                m_Objectives[6] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj8:
                m_Objectives[7] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj9:
                m_Objectives[8] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            case CMD_Obj10:
                m_Objectives[9] = static_cast<eObjectiveType>(rwSwap32(it->GetAs_UInt32()));
                break;
            }
        }
        if (attr.IsInstanceCreationPacket())
            m_EventHandler.Register(this, attr.GetInstanceId());
    }

    // CD2 0x824591E8: scans the packet's system commands for the global command list.
    void cSecondaryObjectivesInfo::HandleSystemCommands(const RWS::CAttributePacket &packet)
    {
        cSystemCommandIterator iter;
        Ext_82F032D8(&iter, &packet, g_8308C548);
        if (!iter.m_pNode->m_nCommand)
            return;
        do
        {
            if (Ext_82B2B700(Ext_82F03018(&iter)) == 1)
                break;
            Ext_82F02FD8(&iter);
        } while (iter.m_pNode->m_nCommand);
    }

    Fun_Runtime::cClass &cMission::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cMissionClass = new Fun_Runtime::cClass(0x403, "cMission", 0x3C0);
        return *cMissionClass;
    }

    cMission::cMission()
        : m_eGlobalMissionState(eGMS_Invalid)
        , m_fSquadSwitchTimer(5.0f)
        , m_SecondaryObjectiveCompletionStatus(0)
        , m_bLocallyBlocked(false)
        , m_nBlockedNodes(0)
        , m_pParentMission(0)
        , m_pCompletionZone(0)
        , m_eMissionState(0xFF)
        , m_nMissionTier(-1)
        , m_aAssociatedZoneGUIDs(0)
        , m_apAssociatedARZone(0)
        , m_nNumAssociatedARZones(0)
        , m_nLocNameID(0)
        , m_pSecondaryObjectivesInfo(0)
        , m_bCompletionFlag(false)
        , m_bResetFlag(false)
    {
    }

    cMission::~cMission()
    {
        if (m_aAssociatedZoneGUIDs)
        {
            delete[] m_aAssociatedZoneGUIDs;
            m_aAssociatedZoneGUIDs = 0;
        }
        if (m_apAssociatedARZone)
        {
            delete[] m_apAssociatedARZone;
            m_apAssociatedARZone = 0;
        }
        if (m_abAssociatedZonesEnabled)
        {
            delete[] m_abAssociatedZonesEnabled;
            m_abAssociatedZonesEnabled = 0;
        }
    }

    void cMission::Activate()
    {
        cMissionBase::Activate();
        InitReplication();
        if (IsAuthority())
            SetGlobalMissionState(m_nMissionTier >= 0 ? eGMS_Uncompletable : eGMS_Incomplete, true);
        for (tMCPropList::iterator it = m_lMissionCriticalProps.begin(); it != m_lMissionCriticalProps.end(); ++it)
        {
            UI::Map::AddMissionMarker(*it);
            UI::HUD::EnvMarkers::AddMissionMarker(*it);
        }
        m_bLocallyBlocked = false;
        m_nBlockedNodes = 0;
        m_fSquadSwitchTimer = 5.0f;
    }

    void cMission::Deactivate()
    {
        cMissionBase::Deactivate();
        TermReplication();
        SetGlobalMissionState(eGMS_Invalid, true);
        for (tMCPropList::iterator it = m_lMissionCriticalProps.begin(); it != m_lMissionCriticalProps.end(); ++it)
        {
            UI::Map::RemoveMarker(UI::Map::eMarkerType_Mission, *it);
            UI::HUD::EnvMarkers::RemoveMissionMarker(*it);
        }
    }

    void cMission::EnableCompletion()
    {
        if (IsAuthority() && m_eGlobalMissionState == eGMS_Uncompletable)
            SetGlobalMissionState(eGMS_Incomplete, true);
    }

    void cMission::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        cMissionBase::HandleAttributes(attr);
        for (RWS::CAttributeCommandIterator it(attr, "cMission"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_CriticalProps:
                {
                    const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                    unsigned int nNum = pList->Num();
                    for (unsigned int i = 0; i < nNum; ++i)
                    {
                        RWS::RWSGUID guid = pList->GetGUID(i);
                        cMissionCriticalPropSpawnPoint *pProp =
                            Editor::cGUIDLinker<cMissionCriticalPropSpawnPoint>::LinkToObject(guid);
                        if (pProp)
                        {
                            pProp->SetOwningMission(this);
                            m_lMissionCriticalProps.push_back(pProp);
                        }
                    }
                }
                break;
            case CMD_AssociatedARZones:
                {
                    const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                    m_nNumAssociatedARZones = pList->Num();
                    m_apAssociatedARZone = new GangManager::tARZoneData *[m_nNumAssociatedARZones];
                    m_abAssociatedZonesEnabled = new bool[m_nNumAssociatedARZones];
                    m_aAssociatedZoneGUIDs = new RWS::RWSGUID[m_nNumAssociatedARZones];
                    for (unsigned int i = 0; i < m_nNumAssociatedARZones; ++i)
                    {
                        m_aAssociatedZoneGUIDs[i] = pList->GetGUID(i);
                        m_apAssociatedARZone[i] = 0;
                        m_abAssociatedZonesEnabled[i] = true;
                    }
                }
                break;
            case CMD_MissionLocName:
                {
                    // CD2 keeps the command across the manager call and takes its string after it.
                    const RWS::CAttributeCommand *pCommand = it.operator->();
                    GameManagement::cLocStringManager *pLocStrings = GameManagement::RetLocStringManager();
                    m_nLocNameID = pLocStrings->GetStringID(pCommand->GetAs_char_ptr());
                }
                break;
            case CMD_SecondaryObjectives:
                {
                    RWS::RWSGUID guid = it->GetAs_RWSGUID();
                    cSecondaryObjectivesInfo *pInfo = Editor::cGUIDLinker<cSecondaryObjectivesInfo>::LinkToObject(guid);
                    if (pInfo)
                        m_pSecondaryObjectivesInfo = pInfo;
                }
                break;
            }
        }
        if (attr.IsInstanceCreationPacket())
        {
            m_EventHandler.Register(this, attr.GetInstanceId());
            m_nMissionIndex = cMissionManager::ms_pMissionManager->RegisterMission(this);
        }
    }

    void cMission::OnEnterComplete()
    {
        if (m_pParentMission)
            m_pParentMission->OnChildMissionCompleted(this);
    }

    void cMission::SetGlobalMissionState(etGlobalMissionState eNewGlobalMissionState, bool bAutoSave)
    {
        etGlobalMissionState eOldGlobalMissionState = m_eGlobalMissionState;
        if (eNewGlobalMissionState == eOldGlobalMissionState)
            return;
        OnLeaveGlobalMissionState(m_eGlobalMissionState);
        m_eGlobalMissionState = eNewGlobalMissionState;
        if (eOldGlobalMissionState == eGMS_Incomplete && m_pCompletionZone)
            m_pCompletionZone->TermTriggerZone();
        switch (m_eGlobalMissionState)
        {
        case eGMS_Uncompletable:
            SetSquadGroup(eSG_B);
            break;
        case eGMS_Incomplete:
            SetSquadGroup(eSG_B);
            if (m_pCompletionZone)
                m_pCompletionZone->InitTriggerZone();
            if (m_nMissionTier >= 0)
                cMissionManager::ms_pMissionManager->UpdateMissionProgressionStatus();
            break;
        case eGMS_Complete:
            if (!Ext_8264FA50())
                TriggerCompletionVOA();
            SetSquadGroup(eSG_C);
            cMissionManager::ms_pMissionManager->OnMissionComplete(this);
            break;
        case eGMS_Invalid:
            SetSquadGroup(eSG_None);
            break;
        }
        OnEnterGlobalMissionState(m_eGlobalMissionState);
        if (eOldGlobalMissionState == eGMS_Uncompletable && m_eGlobalMissionState != eGMS_Invalid)
            OnMissionUnlocked();
        if (bAutoSave)
            SaveGame::AutoSave(SaveGame::eSaveType_City, false);
    }

    void cMission::SetMissionState(unsigned char nMissionState, bool bAllowAutoSave)
    {
        bool bSave = false;
        unsigned char nOldMissionState = m_eMissionState;
        if (nOldMissionState == nMissionState)
            return;
        if (bAllowAutoSave && SaveGame::CanAutoSave(SaveGame::eSaveType_City))
        {
            // The save states of the old and the new mission state decide whether the change is worth a save.
            unsigned char nGlobalMissionState = m_eGlobalMissionState;
            unsigned char nOldSaveState = nOldMissionState;
            unsigned char nNewSaveState = nMissionState;
            GetSaveStateForMissionState(nGlobalMissionState, nOldSaveState);
            GetSaveStateForMissionState(nGlobalMissionState, nNewSaveState);
            if (nOldSaveState != nNewSaveState)
                bSave = true;
        }
        OnLeaveMissionState(m_eMissionState);
        OnTransitionMissionState(nMissionState);
        OnEnterMissionState(nMissionState);
        if (bSave)
            SaveGame::AutoSave(SaveGame::eSaveType_City, false);
    }

    void cMission::OnSquadGroupBlockedMessage(bool bGroupBlocked, unsigned char nNodeID)
    {
        if (m_bUseSquadGroupTransitionManagement && IsAuthority())
        {
            unsigned short nMask = 1 << nNodeID;
            if (bGroupBlocked)
                m_nBlockedNodes |= nMask;
            else
                m_nBlockedNodes &= ~nMask;
        }
    }

    void cMission::TickSquadSwitch(float dT)
    {
        if (!m_bSquadSwitchBlocked)
            return;
        bool bBlocked = false;
        if (m_eActiveSquadGroup < eSG_NumGroups)
        {
            const tSquadSpawnPointList::iterator itEnd = m_lSquadGroups[m_eActiveSquadGroup].end();
            for (tSquadSpawnPointList::iterator it = m_lSquadGroups[m_eActiveSquadGroup].begin(); it != itEnd; ++it)
            {
                if ((*it)->HasSpawnedMembers())
                {
                    bBlocked = true;
                    break;
                }
            }
        }
        if (IsAuthority())
        {
            unsigned short nMask = 1 << Network::g_NetP2P.RetLocalNodeID();
            if (bBlocked)
                m_nBlockedNodes |= nMask;
            else
                m_nBlockedNodes &= ~nMask;
            if (!m_nBlockedNodes)
            {
                m_fSquadSwitchTimer -= dT;
                if (m_fSquadSwitchTimer >= 0.0f)
                    return;
                ActivatePendingSquadGroup();
            }
            m_fSquadSwitchTimer = 5.0f;
        }
        else if (m_bLocallyBlocked != bBlocked)
        {
            cMissionManager::NetSendSquadGroupBlockedMesage(this, bBlocked);
            m_bLocallyBlocked = bBlocked;
        }
    }

    void cMission::TickUpdate(float)
    {
        if (m_eGlobalMissionState == eGMS_Incomplete && IsAuthority() && m_pCompletionZone &&
            m_pCompletionZone->RetNumContainedPlayers() != 0 &&
            RWS::Time::RetGameTime() > m_pCompletionZone->RetCompletionGameTime())
            SetGlobalMissionState(eGMS_Complete, true);
    }

    cSecondaryObjectivesInfo::eObjectiveType cMission::RetFirstUncompletedSecondaryObjective() const
    {
        if (!m_pSecondaryObjectivesInfo)
            return cSecondaryObjectivesInfo::eObjectiveType_None;
        int n = 0;
        int bit = 1;
        while ((m_SecondaryObjectiveCompletionStatus & bit) != 0)
        {
            if (n >= 10)
                break;
            bit <<= 1;
            ++n;
        }
        if (n == 10)
            return cSecondaryObjectivesInfo::eObjectiveType_None;
        if (n >= m_pSecondaryObjectivesInfo->RetNumObjectives())
            return cSecondaryObjectivesInfo::eObjectiveType_None;
        return m_pSecondaryObjectivesInfo->RetObjective(n);
    }

    void cMission::ReplicateInitialFields()
    {
        if (m_eGlobalMissionState == eGMS_Invalid)
            SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, 0);
        // CD2 tests the global state again against 0xFF for field 1 (0x8245A278).
        if (m_eGlobalMissionState == 0xFF)
            SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, 1);
        if (!m_bSquadSwitchBlocked)
        {
            SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, 2);
            SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, 3);
        }
        g_pActiveReplicationClass->_AllocateUInt8(static_cast<unsigned char>(m_eGlobalMissionState), 0, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateUInt8(m_eMissionState, 1, sReplicatedField::WriteReliable);
        if (m_bUseSquadGroupTransitionManagement)
        {
            unsigned char nGroup = static_cast<unsigned char>(m_eActiveSquadGroup);
            g_pActiveReplicationClass->_AllocateBool(m_bSquadSwitchBlocked, 2, sReplicatedField::WriteReliable);
            g_pActiveReplicationClass->_AllocateUInt8Bits(nGroup, 3, 4, sReplicatedField::WriteReliable);
        }
        m_ForceReliableThisFrame = 1;
    }

    bool cMission::AddChildMission(cMission *pChildMission)
    {
        if (pChildMission->SetParentMission(this))
        {
            m_lChildMissions.push_back(pChildMission);
            return true;
        }
        return false;
    }

    void cMission::SetAssociatedZonesEnabled(bool bEnabled)
    {
        for (unsigned int i = 0; i < m_nNumAssociatedARZones; ++i)
            TrySetZoneEnabled(i, bEnabled);
    }

    void cMission::SetCompletionFlag(bool value)
    {
        m_bCompletionFlag = value;
        m_bResetFlag = false;
        if (value && m_pParentMission)
            m_pParentMission->SetCompletionFlag(value);
    }

    // CD2 0x82459CF0 / 0x82459DC8: the cLoadSaveObject overrides, compiled with this at the +0x260 subobject.
    void cMission::Load(SaveGame::cLoadStream *pStream)
    {
        unsigned char nGlobalMissionState = eGMS_Invalid;
        if (!pStream->ReadUInt8InRange0To3(nGlobalMissionState))
            return;
        unsigned char nMissionState = 0;
        if (!pStream->Read(&nMissionState, 1))
            return;
        unsigned int nSecondaryObjectiveCompletionStatus;
        if (!pStream->Read(&nSecondaryObjectiveCompletionStatus, 4))
            return;
        if (IsAuthority())
        {
            SetMissionState(nMissionState, false);
            if (nGlobalMissionState > m_eGlobalMissionState)
                SetGlobalMissionState(static_cast<etGlobalMissionState>(nGlobalMissionState), false);
            m_SecondaryObjectiveCompletionStatus = nSecondaryObjectiveCompletionStatus;
        }
    }

    void cMission::Save(SaveGame::cSaveStream *pStream)
    {
        unsigned char nGlobalMissionState = m_eGlobalMissionState;
        unsigned char nMissionState = m_eMissionState;
        GetSaveStateForMissionState(nGlobalMissionState, nMissionState);
        pStream->WriteUInt8(nGlobalMissionState);
        pStream->WriteUInt8(nMissionState);
        unsigned int nSecondaryObjectiveCompletionStatus = m_SecondaryObjectiveCompletionStatus;
        pStream->WriteUInt32(&nSecondaryObjectiveCompletionStatus);
    }

    void cMission::SetResetFlag(bool value)
    {
        // This source order reproduces CD2's stores in the tail-recursive parent path.
        m_bCompletionFlag = false;
        m_bResetFlag = value;
        if (value && m_pParentMission)
            m_pParentMission->SetResetFlag(value);
    }

}

namespace Fun_Runtime
{
    // CD2 0x8245A558: the 12-byte node allocator shared by the pointer lists.
    cListNode *AllocListNode()
    {
        return static_cast<cListNode *>(FunMalloc(sizeof(cListNode), __alignof(cListNode), 0));
    }
}
