// src/Network/NetP2P.cpp
//
// RuffKing's NetP2P.obj (Libraries/Shared/Network/NetP2P.cpp): the peers of the session. Only the functions that
// netcrackdown.cpp's session functions and the LOD managers' updates need in their link are here; config/splits.txt has the address range.

#include "network/NetP2P.h"
#include <vector>

namespace Network
{
    bool NetP2P::IsNodeInGame(unsigned char nNodeID)
    {
        if (nNodeID == 0xFF)
            return false;
        if (m_bLocalSession && nNodeID == RetLocalNodeID())
            return true;
        Node *pNode = RetNode(nNodeID);
        return pNode && pNode->bInGame;
    }

    unsigned char NetP2P::RetNumConnectedNodes() const
    {
        int nNodes = 0;
        for (const Node *pNode = m_aNodes; pNode != m_aNodes + 16; ++pNode)
        {
            if (pNode && pNode->nNodeType && pNode->nNodeState == eNS_AVAILABLE && pNode != m_pLocalNode)
                ++nNodes;
        }
        return nNodes;
    }

    // The bytes that wait in all of the node's send channels.
    unsigned int NetP2P::RetQueueSizeBytes(unsigned char nNodeID)
    {
        if (g_hLocalEndpoint)
        {
            unsigned int nBytes = 0;
            if (RetLocalNodeID() != nNodeID && IsNodeInGame(nNodeID))
            {
                DWORD nChannels = 0;
                Node *pNode = RetNode(nNodeID);
                XrnmGetAllChannels(pNode->hLink, 0, &nChannels, XRNM_FLAG_GET_ALL_CHANNELS_SEND);
                if (nChannels)
                {
                    std::vector<XRNM_CHANNEL_ID> vChannels(nChannels);
                    XrnmGetAllChannels(pNode->hLink, &vChannels[0], &nChannels, XRNM_FLAG_GET_ALL_CHANNELS_SEND);
                    for (std::vector<XRNM_CHANNEL_ID>::iterator it = vChannels.begin(); it != vChannels.end(); ++it)
                    {
                        DWORD nChannelBytes = 0;
                        XrnmQueryInfo(pNode->hLink, *it, XRNM_INFO_TYPE_SEND_CHANNEL_QUEUED_BYTES, &nChannelBytes,
                            sizeof(nChannelBytes));
                        nBytes += nChannelBytes;
                    }
                }
            }
            return nBytes;
        }
        return 0;
    }

    unsigned long NetP2P::RetAvgRTT(const unsigned char nNodeID)
    {
        if (RetLocalNodeID() != nNodeID)
        {
            Node *pNode = RetNode(nNodeID);
            if (pNode->hLink)
            {
                DWORD nAvgRTT = 0;
                if (XrnmQueryInfo(pNode->hLink, 0, XRNM_INFO_TYPE_LINK_AVERAGE_RTT, &nAvgRTT, sizeof(nAvgRTT)) == S_OK)
                    return nAvgRTT;
            }
        }
        return (unsigned long)-1;
    }
}
