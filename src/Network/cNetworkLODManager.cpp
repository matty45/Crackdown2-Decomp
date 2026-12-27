// src/Network/cNetworkLODManager.cpp
//
// RuffKing's cNetworkLODManager.obj (Libraries/Shared/Network): which level of detail each replicated object has for each
// network node. The address range and its evidence are in config/splits.txt. The open functions:
//     py -I tools/cd2.py tasks src/Network/cNetworkLODManager.cpp

#include "network/cNetworkLODManager.h"
#include "network/cReplicatedClass.h"
#include "network/cReplicationManager.h"
#include "network/NetP2P.h"
#include "network/NetThrottler.h"
#include "network/SNetGlobalData.h"
#include "PHYSICS/cNetDynamicBody.h"

namespace Network
{
    cNetworkLODManager g_LODManager;

    // Burn's names: the round-trip time in milliseconds that a link of each send rate, in bits a second, should have.
    static const float s_afDynamicLODRTT[5] = { 280.0f, 120.0f, 90.0f, 80.0f, 80.0f };
    static const float s_afDynamicLODThrottle[5] = { 64000.0f, 128000.0f, 192000.0f, 256000.0f, 512000.0f };

    cNetworkLODManager::cNetworkLODManager()
    {
        for (int i = 0; i < 16; ++i)
            m_SubManager[i].Init(i, false);
        memset(m_fDynamicLODScalars, 0, sizeof(m_fDynamicLODScalars));
    }

    void cNetworkLODManager::Update(float dt)
    {
        for (int i = 0; i < 16; ++i)
        {
            if (i != RetLocalNodeID() && g_NetP2P.IsValidNode(i))
            {
                UpdateDynamicLODForNode(i);
                if (Throttler::It().ShouldLet(i))
                    m_SubManager[i].PreUpdate(false);
            }
        }
        for (int i = 0; i < 16; ++i)
        {
            if (i != RetLocalNodeID() && g_NetP2P.IsValidNode(i))
            {
                if (Throttler::It().ShouldLet(i))
                    m_SubManager[i].Update(dt);
            }
        }
    }

    void cNetworkLODManager::UpdateDynamicLODForNode(unsigned int nNodeID)
    {
        unsigned long nThrottleRate = g_NetP2P.RetCachedThrottleRate(nNodeID);
        unsigned long nRTT = g_NetP2P.RetAvgRTT(nNodeID);
        float fRTT = s_afDynamicLODThrottle[0];
        for (int i = 0; i < 5; ++i)
        {
            if ((float)nThrottleRate < s_afDynamicLODThrottle[i])
                break;
            fRTT = s_afDynamicLODRTT[i];
        }
        m_fDynamicLODScalars[nNodeID] = (float)nRTT / fRTT;
    }

    // Moves the object to the list of its new level of detail, after telling the node that it now exists there or that it
    // no longer does.
    void cNetworkLODManager::UpdateLOD(cReplicatedClass *pRepClass, unsigned int nNodeID, cNetworkLODSubManager *pSubMan,
        bool bForceInit)
    {
        int nOldLOD = pRepClass->m_LOD[nNodeID];
        pRepClass->CalculateLOD(nNodeID);
        int nNewLOD = pRepClass->m_LOD[nNodeID];
        if (g_NetP2P.IsNodeInGame(nNodeID) || pSubMan->IsReplayManager() || bForceInit)
        {
            if ((!pRepClass->m_bInitPacketSent[nNodeID] && nNewLOD != -1) || bForceInit)
            {
                PHYSICS::cNetDynamicBody *pBody = pRepClass->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass)
                    ? static_cast<PHYSICS::cNetDynamicBody *>(pRepClass) : 0;
                if (!pBody || !pBody->HasNGBFlags(8))
                    g_pReplicationManager->SendInitPacket(pRepClass, nNodeID);
            }
            else if (pRepClass->m_bInitPacketSent[nNodeID] && nNewLOD == -1)
            {
                if (pRepClass->CanSendTermPacketOnNotRelevant())
                    cReplicationManager::SendTermPacket(nNodeID, pRepClass, true, false);
                pRepClass->m_bInitPacketSent[nNodeID] = false;
            }
        }
        if (nOldLOD != nNewLOD)
        {
            if (nOldLOD != -1)
                pSubMan->m_LODLists[nOldLOD].RemoveFromList(pRepClass);
            if (nNewLOD != -1)
                pSubMan->m_LODLists[nNewLOD].AddToList(pRepClass);
        }
    }
}
