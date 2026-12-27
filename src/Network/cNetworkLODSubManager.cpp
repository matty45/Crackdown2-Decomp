// src/Network/cNetworkLODSubManager.cpp
//
// RuffKing's cNetworkLODSubManager.obj (Libraries/Shared/Network): the lists of one node's replicated objects by level of
// detail. The address range and its evidence are in config/splits.txt. The open functions:
//     py -I tools/cd2.py tasks src/Network/cNetworkLODSubManager.cpp

#include "network/cNetworkLODSubManager.h"
#include "network/cNetworkLODManager.h"
#include "network/cReplicatedClass.h"
#include "network/cReplicationManager.h"
#include "network/NetP2P.h"
#include "network/SNetGlobalData.h"
#include "fun_runtime/maths.h"
#include <ppcintrinsics.h>
#include <math.h>

namespace Network
{
    // RuffKing's name and values: the seconds between two packets of an object at each level of detail.
    static const float LOD_TIME_DISTRIBUTION_TABLE[10] = { 0.03f, 0.1f, 0.15f, 0.2f, 0.3f, 0.5f, 0.75f, 1.0f, 2.0f, 5.0f };

    // The first cache lines of the next object to send.
    static inline void PrefetchObject(const cReplicatedClass *pObject)
    {
        __dcbt(0, pObject);
        __dcbt(128, pObject);
        __dcbt(256, pObject);
        __dcbt(384, pObject);
        __dcbt(512, pObject);
    }

    int cNetworkLODSubManager::Update(float dt)
    {
        unsigned int nQueueSize = g_NetP2P.RetQueueSizeBytes(m_nNodeID);
        if (nQueueSize > g_NetP2P.RetMessageDropQueueAvgSize(m_nNodeID))
            m_fThrottleBalance -= 0.025f;
        else if (nQueueSize < g_NetP2P.RetMessageDropQueueAvgSize(m_nNodeID))
            m_fThrottleBalance += 0.025f;
        Fun_Runtime::fClamp(m_fThrottleBalance, ms_fMinThrottleLevel, 2.0f);
        float fScale = m_fThrottleBalance;
        Fun_Runtime::fClamp(fScale, ms_fMinThrottleLevel, 1.0f);
        cLODList *pList = m_LODLists;
        for (int i = 0; i < 10; ++i, ++pList)
        {
            float fItems = (float)pList->m_nItems;
            float fToProcess = Fun_Runtime::fMin(fItems / LOD_TIME_DISTRIBUTION_TABLE[i] * fScale * dt + pList->m_fFraction, fItems);
            float fWhole = floorf(fToProcess);
            const cReplicatedClass *pHead = pList->m_pHead;
            __stfiwx(__fctiwz(fToProcess), 0, &pList->m_nItemsToProcessThisFrame);
            pList->m_fFraction = fToProcess - fWhole;
            PrefetchObject(pHead);
        }
        int nProcessed = 0;
        for (int i = 0; i < 10; ++i)
        {
            for (int j = 0; j < m_LODLists[i].m_nItemsToProcessThisFrame; ++j)
            {
                m_LODLists[i].ProcessNextItem();
                ++nProcessed;
            }
        }
        return nProcessed;
    }

    void cNetworkLODSubManager::PreUpdate(bool bForceInit)
    {
        for (int i = 0; i < SNetworkHeader::eNDT_Invalid; ++i)
        {
            tReplicatedObjectType &rType = g_pReplicationManager->m_aReplicatedTypes[i];
            Fun_Runtime::cListNode *pNode = rType.m_vReplicatedObjects.begin();
            __dcbt(0, pNode->m_pValue);
            while (pNode != rType.m_vReplicatedObjects.end())
            {
                cReplicatedClass *pObject = static_cast<cReplicatedClass *>(pNode->m_pValue);
                pNode = pNode->m_pNext;
                __dcbt(0, pNode->m_pValue);
                pObject->CalculateRelevancy(m_nNodeID);
            }
            pNode = rType.m_vReplicatedObjects.begin();
            __dcbt(0, pNode->m_pValue);
            while (pNode != rType.m_vReplicatedObjects.end())
            {
                cReplicatedClass *pObject = static_cast<cReplicatedClass *>(pNode->m_pValue);
                pNode = pNode->m_pNext;
                __dcbt(0, pNode->m_pValue);
                g_LODManager.UpdateLOD(pObject, m_nNodeID, this, bForceInit);
            }
        }
    }

    cLODList::cLODList() : m_pHead(0), m_nItems(0)
    {
    }

    void cLODList::ProcessNextItem()
    {
        if (m_pHead)
        {
            cReplicatedClass *pNext = m_pHead->m_pNextLODItem[m_nNodeID];
            PrefetchObject(pNext);
            if (IsValidSharedTime())
            {
                if (m_pHead->m_bInitPacketSent[m_nNodeID] && m_pHead->m_LOD[m_nNodeID] > 0)
                {
                    if (GetSharedTime() - m_pHead->m_LastForcedSendTimeStamp[m_nNodeID] > 3000)
                    {
                        if (m_pHead->GetTotalFieldsCount())
                            m_pHead->SetPingedFieldStatesForNode((unsigned char)m_nNodeID);
                        m_pHead->m_LastForcedSendTimeStamp[m_nNodeID] = GetSharedTime();
                    }
                }
            }
            g_pReplicationManager->WriteSingleObject(m_pHead, m_nNodeID);
            if (IsValidSharedTime())
                m_pHead->m_LastSendTimeStamp[m_nNodeID] = GetSharedTime();
            m_pHead = pNext;
        }
    }

    // Keeps the list ordered by the time of the objects' last packets, the oldest at its head.
    void cLODList::AddToList(cReplicatedClass *pObject)
    {
        if (!m_pHead)
        {
            m_pHead = pObject;
            pObject->m_pPrevLODItem[m_nNodeID] = pObject;
            pObject->m_pNextLODItem[m_nNodeID] = pObject;
        }
        else
        {
            cReplicatedClass *pItem = m_pHead;
            for (int i = 0; i < m_nItems; ++i)
            {
                if (pItem->m_LastSendTimeStamp[m_nNodeID] >= pObject->m_LastSendTimeStamp[m_nNodeID])
                    break;
                pItem = pItem->m_pNextLODItem[m_nNodeID];
            }
            cReplicatedClass *pPrev = pItem->m_pPrevLODItem[m_nNodeID];
            pPrev->m_pNextLODItem[m_nNodeID] = pObject;
            pObject->m_pPrevLODItem[m_nNodeID] = pPrev;
            pItem->m_pPrevLODItem[m_nNodeID] = pObject;
            pObject->m_pNextLODItem[m_nNodeID] = pItem;
        }
        ++m_nItems;
    }

    void cLODList::RemoveFromList(cReplicatedClass *pObject)
    {
        if (pObject->m_pPrevLODItem[m_nNodeID] || pObject->m_pNextLODItem[m_nNodeID])
        {
            if (m_nItems == 1)
            {
                m_pHead = 0;
            }
            else
            {
                if (pObject == m_pHead)
                    m_pHead = pObject->m_pNextLODItem[m_nNodeID];
                pObject->m_pPrevLODItem[m_nNodeID]->m_pNextLODItem[m_nNodeID] = pObject->m_pNextLODItem[m_nNodeID];
                pObject->m_pNextLODItem[m_nNodeID]->m_pPrevLODItem[m_nNodeID] = pObject->m_pPrevLODItem[m_nNodeID];
            }
            pObject->m_pPrevLODItem[m_nNodeID] = 0;
            pObject->m_pNextLODItem[m_nNodeID] = 0;
            --m_nItems;
        }
    }

    // CD2 expands it into cNetworkLODManager's constructor (0x82812338). It must stand behind cLODList's constructor: c2
    // compiles an object's functions last first, so it does not know yet which registers that one leaves alone, and
    // keeps its own values in saved ones. That makes the function 76 bytes long, not 80, the first size that is not
    // expanded there.
    cNetworkLODSubManager::cNetworkLODSubManager() : m_nNodeID(-1), m_fThrottleBalance(1.0f)
    {
    }

    void cNetworkLODSubManager::Init(int NodeID, bool bReplay)
    {
        m_nNodeID = NodeID;
        m_bReplay = bReplay;
        for (int i = 0; i < 10; ++i)
            m_LODLists[i].Init(m_nNodeID);
    }
}
