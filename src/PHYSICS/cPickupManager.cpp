// PHYSICS/cPickupManager.cpp: RuffKing's Libraries/Shared/Physics/cPickupManager.cpp. The evidence for its ranges is in
// config/splits.txt.

// Header constants: CD2's initializer run for this object (from 0x82FF07B8) shows these headers' constants in this order.
// RuffKing's object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly
// here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "CHARACTER/cPlayerNetManager.h"
#include "GameManagement/cGameMode.h"
#include "GameManagement/cGameModeManager.h"
#include "PHYSICS/cAudioLogManager.h"
#include "PHYSICS/cPickupManager.h"
#include "PLAYER/cPlayer.h"
#include "SaveGame/cSaveGameManager.h"
#include "UI/Map.h"
#include "cd2/memory.h"
#include "network/NetObjectID.h"
#include "network/SBitStream.h"
#include "network/SNetGlobalData.h"
#include "rws/logic.h"
#include "rws/msg.h"
#include <string.h>

namespace PHYSICS
{
    namespace PICKUP
    {
        // RuffKing's names and types: a pickup's network ID has 15 bits (cDynamicPickup::GetNumObjectIDBits), and the ones
        // the type leaves are the index. CD2 computes nTYPE_BITS (0x83202860) at compile time, as it does the constants
        // of the shared headers that are copied from another one, so only the two after it have an initializer.
        static unsigned int nNUM_PICKUP_TYPE_BITS = 5;
        static const int nTYPE_BITS = nNUM_PICKUP_TYPE_BITS;
        static const int nPICKUP_ID_BITS = 15 - nTYPE_BITS;
        static const int nPICKUP_INDEX_MASK = (1 << nPICKUP_ID_BITS) - 1;

        cPickupManager *g_pPickupManager;
        bool cPickupManager::s_bEnablePickups = true;

        // CD2 0x8270B320.
        void InitialisePickupManager()
        {
            g_pPickupManager = new cPickupManager;
            InitAudioLogManager();
        }

        // CD2 0x8270B3C8.
        void TerminatePickupManager()
        {
            if (g_pPickupManager)
            {
                delete g_pPickupManager;
                g_pPickupManager = 0;
            }
            TermAudioLogManager();
        }

        // RuffKing's (out of line there, 0x828149B8, 0x82814A08 and 0x82815130). CD2 expands all three wherever they are
        // called (0x8270C3A0, 0x8270C580, 0x8270C9D8, and 0x8283CAB4 in another object) and keeps no copy.
        unsigned int cPickupManager::GetNetPickupID(int nType, int nIndex)
        {
            return (nType << nPICKUP_ID_BITS) | nIndex;
        }

        unsigned int cPickupManager::GetIndexFromPickupID(int nPickupID)
        {
            return nPickupID & nPICKUP_INDEX_MASK;
        }

        unsigned int cPickupManager::GetTypeFromPickupID(int nPickupID)
        {
            return nPickupID >> nPICKUP_ID_BITS;
        }

        // CD2 0x8270B448.
        cPickupManager::cPickupManager()
        {
            m_DynamicPickupPool.Init(new Fun_Runtime::cPool<tDynamicPickupNode, NUM_DYNAMIC_PICKUPS>);
            memset(m_pPickups, 0, sizeof(m_pPickups));
            for (int i = 0; i < SIMPLE_GRID_RES; ++i)
            {
                for (int j = 0; j < SIMPLE_GRID_RES; ++j)
                    m_pSimpleSpacialGrid[i][j].PickupsInZone = 0;
            }
            m_NextPickupID = 0;
            m_NumHiddenPickups = 0;
            m_NumAgilityPickups = 0;
            m_NumOnlineOrbPickups = 0;
            m_NumCollectedHiddenPickups = 0;
            m_NumCollectedAgilityPickups = 0;
            m_NumCollectedOnlineOrbPickups = 0;
            for (int i = 0; i < eArea_Num; ++i)
            {
                m_NumHiddenPickupsInArea[i] = 0;
                m_NumAgilityPickupsInArea[i] = 0;
                m_NumOnlineOrbPickupsInArea[i] = 0;
                m_NumCollectedHiddenPickupsInArea[i] = 0;
                m_NumCollectedAgilityPickupsInArea[i] = 0;
                m_NumCollectedOnlineOrbPickupsInArea[i] = 0;
            }
            m_LastAgilityPickupsTime = -1;
            m_LastHiddenPickupsTime = -1;
            g_pPickupManager = this;
            LinkMsg(RWS::iMsgRunningPostTick, 0, 0x8000);
            SaveGame::Register(SaveGame::eSaveType_Agent, SaveGame::eSaveChunk_Pickups, this);
        }

        // CD2 0x8270B630.
        cPickupManager::~cPickupManager()
        {
            SaveGame::Unregister(SaveGame::eSaveType_Agent, SaveGame::eSaveChunk_Pickups, this);
            UnLinkMsg(RWS::iMsgRunningPostTick);
            g_pPickupManager = 0;
            for (tDynamicPickupNode *pNode = m_DynamicPickupPool.GetHead(); pNode; pNode = pNode->m_pNext)
                pNode->m_Data.Term();
            m_DynamicPickupPool.Clear();
        }

        // CD2 0x8270B708.
        void cPickupManager::HandleEvents(RWS::CMsg &Msg)
        {
            if (Msg.Id == RWS::iMsgRunningPostTick)
            {
                if (s_bEnablePickups)
                    DrawClosePickups();
                UpdateDynamicPickups();
            }
        }

        // CD2 0x8270BA38.
        int cPickupManager::RegisterPickup(cPickupBase *pPickup)
        {
            m_pPickups[m_NextPickupID] = pPickup;
            int nPickupID = m_NextPickupID;
            AddPickupToGrid(pPickup);
            ++m_NextPickupID;
            switch (pPickup->GetType())
            {
            case 4:
                ++m_NumHiddenPickups;
                ++m_NumHiddenPickupsInArea[pPickup->GetArea()];
                break;
            case 0:
            case 1:
            case 2:
            case 3:
                ++m_NumAgilityPickups;
                ++m_NumAgilityPickupsInArea[pPickup->GetArea()];
                break;
            case 10:
                ++m_NumOnlineOrbPickups;
                ++m_NumOnlineOrbPickupsInArea[pPickup->GetArea()];
                break;
            }
            return nPickupID;
        }

        // CD2 0x8239F9B8.
        void cPickupManager::GetGridSpaceFromWorldCoords(const Fun_Runtime::Vec3 *pWorldPos, int *X, int *Y)
        {
            Fun_Runtime::Vec3 vPos(pWorldPos->x, pWorldPos->y, -pWorldPos->z);
            Fun_Runtime::Vec3 vOffset;
            vOffset.x = 1000.0f;
            vOffset.y = 1000.0f;
            vPos = vPos + vOffset;
            *X = static_cast<int>(vPos.x * 0.01f);
            *Y = static_cast<int>(vPos.z * 0.01f);
            if (*X >= SIMPLE_GRID_RES)
                *X = SIMPLE_GRID_RES - 1;
            if (*Y >= SIMPLE_GRID_RES)
                *Y = SIMPLE_GRID_RES - 1;
            if (*X < 0)
                *X = 0;
            if (*Y < 0)
                *Y = 0;
        }

        // CD2 0x8270C048.
        void cPickupManager::AddPickupToGrid(cPickupBase *pPickup)
        {
            int X = 0;
            int Y = 0;
            Fun_Runtime::Vec3 vPosition = pPickup->GetPosition();
            GetGridSpaceFromWorldCoords(&vPosition, &X, &Y);
            cPickupBase *pCurrent = m_pSimpleSpacialGrid[X][Y].PickupsInZone;
            if (pCurrent)
            {
                while (pCurrent->RetNextPickup())
                    pCurrent = pCurrent->RetNextPickup();
                pCurrent->SetNextPickup(pPickup);
            }
            else
            {
                m_pSimpleSpacialGrid[X][Y].PickupsInZone = pPickup;
                pPickup->SetNextPickup(0);
            }
        }

        // CD2 0x8270C100.
        void cPickupManager::RemovePickupFromGrid(cPickupBase *pPickup)
        {
            int X = 0;
            int Y = 0;
            Fun_Runtime::Vec3 vPosition = pPickup->GetPosition();
            GetGridSpaceFromWorldCoords(&vPosition, &X, &Y);
            cPickupBase *pCurrent = m_pSimpleSpacialGrid[X][Y].PickupsInZone;
            if (pCurrent == pPickup)
            {
                m_pSimpleSpacialGrid[X][Y].PickupsInZone = pPickup->RetNextPickup();
                pPickup->SetNextPickup(0);
            }
            else if (pCurrent)
            {
                while (pCurrent->RetNextPickup() != pPickup)
                    pCurrent = pCurrent->RetNextPickup();
                pCurrent->SetNextPickup(pPickup->RetNextPickup());
                pPickup->SetNextPickup(0);
            }
        }

        // CD2 0x8270C1D0.
        cPickupManager::tDynamicPickupNode *cPickupManager::AddDynamicPickupToWorld(const Fun_Runtime::Vec3 &Pos,
                                                                                    int nType)
        {
            cDynamicPickup *pPickup = m_DynamicPickupPool.AddHead();
            pPickup->m_vVelocity = Fun_Runtime::Vec3();
            pPickup->ReInit();
            pPickup->SetType(nType);
            pPickup->m_bMotionActive = false;
            pPickup->SetPosition(Pos);
            pPickup->m_pSpawnPoint = 0;
            AddPickupToGrid(pPickup);
            pPickup->m_pNode = m_DynamicPickupPool.GetHead();
            if (nType < 22 || nType > 25)
                UI::Map::AddPickupMarker(pPickup);
            return m_DynamicPickupPool.GetHead();
        }

        // CD2 0x8270C2C8.
        void cPickupManager::RemoveDynamicPickupFromWorld(tDynamicPickupNode *pNode)
        {
            cDynamicPickup *pPickup = &pNode->m_Data;
            int nType = pPickup->GetType();
            RemovePickupFromGrid(pPickup);
            if (nType < 22 || nType > 25)
                UI::Map::RemovePickupMarker(pPickup);
            pPickup->Term();
            m_DynamicPickupPool.RemoveNode(pNode);
        }

        // CD2 0x8270C3A0.
        cDynamicPickup *cPickupManager::ProcessDynamicPickupInitMsg(unsigned int nObjectID, unsigned int nSentNodeID,
                                                                    const Fun_Runtime::Vec3 &vPosition,
                                                                    unsigned int nTimeStamp)
        {
            int nTypeID = GetTypeFromPickupID(nObjectID);
            int nIndex = GetIndexFromPickupID(nObjectID);
            cDynamicPickup *pPickup = FindDynamicPickupInHash(nObjectID);
            if (pPickup)
            {
                if (pPickup->IsAuthority())
                {
                    if (Network::RetLocalNodeID() < nSentNodeID)
                        return 0;
                    pPickup->TermReplicatedClass();
                }
            }
            else
            {
                tDynamicPickupNode *pNode = AddDynamicPickupToWorld(vPosition, nTypeID);
                pPickup = &pNode->m_Data;
                pPickup->SetReplicatedObjectID(nObjectID);
                CNetHashTable::NetObjectIDAdd(nObjectID, SNetworkHeader::eNDT_DynamicPickup, pPickup);
                GameManagement::cGameMode *pGameMode = GameManagement::RetGameModeManager()->RetFrontEndGameMode();
                if (pGameMode)
                    pGameMode->AttachSimulatedPickup(pNode, nTypeID, nIndex);
            }
            pPickup->m_nNodeID = nSentNodeID;
            pPickup->SetNetRole(eNR_SimulatedProxy);
            pPickup->SetOwnerShipTimeStamp(nTimeStamp);
            pPickup->SetActive(true);
            return pPickup;
        }

        // CD2 0x8270C580.
        void cPickupManager::ProcessDynamicPickupTermMsg(unsigned int nObjectID, unsigned int)
        {
            cDynamicPickup *pPickup = FindDynamicPickupInHash(nObjectID);
            int nTypeID = GetTypeFromPickupID(nObjectID);
            int nIndex = GetIndexFromPickupID(nObjectID);
            if (pPickup)
            {
                GameManagement::cGameMode *pGameMode = GameManagement::RetGameModeManager()->RetFrontEndGameMode();
                if (pGameMode)
                    pGameMode->DetachSimulatedPickup(pPickup->m_pNode, nTypeID, nIndex);
                RemoveDynamicPickupFromWorld(pPickup->m_pNode);
            }
        }

        // CD2 0x8270C9D8.
        cPickupManager::tDynamicPickupNode *cPickupManager::AddNetAuthDynamicPickup(const Fun_Runtime::Vec3 &Pos,
                                                                                    int nType, unsigned char nHostID,
                                                                                    unsigned int nIndex)
        {
            tDynamicPickupNode *pNode = AddDynamicPickupToWorld(Pos, nType);
            if (pNode)
            {
                cDynamicPickup *pPickup = &pNode->m_Data;
                pPickup->SetNetRole(eNR_Authority);
                pPickup->SetReplicatedObjectID(GetNetPickupID(nType, nIndex));
                pPickup->m_nNodeID = nHostID;
                pPickup->InitReplicatedClass(pPickup, true);
                pPickup->SetOwnerShipTimeStamp(Network::GetSharedTime());
            }
            return pNode;
        }

        // CD2 0x8270CAB8.
        void cPickupManager::RemoveNetAuthDynamicPickup(tDynamicPickupNode *pNode)
        {
            if (pNode)
            {
                Network::cReplicationManager::BroadcastTermPacket(&pNode->m_Data, true, true, false);
                RemoveDynamicPickupFromWorld(pNode);
            }
        }
    }
}
