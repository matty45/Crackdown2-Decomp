// STAND-IN: RuffKing's Network::NetP2P (Network/NetP2P.h), the peers of the session: the node table and the test the
// replication code makes on it. CD2's object is at 0x8392A830, its nodes (0x100 bytes each) from +0x8.
#ifndef CD2_NETWORK_NETP2P_H
#define CD2_NETWORK_NETP2P_H

#include "cd2/layout.h"
#include "GDb/cDebugPageHandler.h"
#include <xtl.h>
#include <xrnm.h>

namespace Network
{
    class NetP2P : public GDb::cDebugPageHandler
    {
    public:
        // RuffKing's names and values.
        enum eNodeState
        {
            eNS_PENDING = 0,
            eNS_ACTIVATING,
            eNS_AVAILABLE,
        };
        // RuffKing's names; CD2's Node is 8 bytes larger, so its link state stands at 0xC0 instead of 0xB8
        // (cNetworkLODSubManager::Update, 0x823C2270, reads the trigger level at +0xF4).
        struct LinkQueueState
        {
            unsigned int anSendQueueByteAvgStore[10];   // 0x0
            unsigned char nCurrentIndex;                // 0x28
            unsigned int nCurrentSendQueueByteAvg;      // 0x2C
            unsigned long dwThrottleRate;               // 0x30
            unsigned int nMessageDropQueueSizeTriggerLevel;     // 0x34
            unsigned int nSoftMessageDropQueueSizeTriggerLevel; // 0x38
        };
        // RuffKing's names; the members marked unknown are not modelled.
        struct Node
        {
            XNADDR xnaddr;                              // 0x0
            unsigned long hLink;                        // 0x24
            unsigned char nNodeType;                    // 0x28
            unsigned char nNodeState;                   // 0x29
            unsigned char nNodeID;                      // 0x2A
            unsigned char nGenerationID;                // 0x2B
            bool bInGame;                               // 0x2C
            unsigned char m_unknown2D[0xC0 - 0x2D];
            LinkQueueState m_LinkState;                 // 0xC0
            unsigned char m_unknownFC[0x100 - 0xFC];

            CD2_LAYOUT_CHECKS(Node, CD2_SIZE(Node, 0x100) CD2_OFFSET(Node, nNodeType, 0x28)
                CD2_OFFSET(Node, nNodeID, 0x2A) CD2_OFFSET(Node, m_LinkState, 0xC0))
        };

        // RuffKing's (out of line there, 0x829C4388 for the test); CD2 expands both.
        Node *RetNode(unsigned char nNodeID) { return &m_aNodes[nNodeID]; }
        bool IsValidNode(unsigned char nNodeID)
        {
            Node *pNode = RetNode(nNodeID);
            if (pNode && pNode->nNodeType && pNode->nNodeState == eNS_AVAILABLE)
                return true;
            return false;
        }
        // RuffKing's inline (its copy 0x829B36D0): the first node of a local session.
        unsigned char RetLocalNodeID()
        {
            if (m_bLocalSession)
            {
                if (!m_pLocalNode || m_pLocalNode->nNodeID == 0xFF)
                    return 0;
                return m_pLocalNode->nNodeID;
            }
            if (m_pLocalNode)
                return m_pLocalNode->nNodeID;
            return 0xFF;
        }
        // RuffKing's inline (its copy 0x829B3758).
        unsigned char RetHostNodeID()
        {
            if (m_bLocalSession)
            {
                if (!m_pLocalNode || m_pLocalNode->nNodeID == 0xFF)
                    return 0;
                return m_pLocalNode->nNodeID;
            }
            if (m_pHostNode)
                return m_pHostNode->nNodeID;
            return 0xFF;
        }
        // RuffKing's names; its Network::IsSinglePlayerGame reads m_bLocalSession.
        bool IsLocalSession() const { return m_bLocalSession; }
        bool IsNodeInGame(unsigned char nNodeID);               // CD2 0x828244F0
        unsigned char RetNumConnectedNodes() const;             // CD2 0x82824578
        unsigned int RetQueueSizeBytes(unsigned char nNodeID);  // CD2 0x82824788
        unsigned long RetAvgRTT(const unsigned char nNodeID);   // CD2 0x828248D0
        // RuffKing's (out of line there, 0x829C2568); CD2 expands it into Network::RetNumNodes (0x8281B508).
        unsigned char RetNumNodes() const
        {
            int nNodes = 0;
            for (const Node *pNode = m_aNodes; pNode != m_aNodes + 16; ++pNode)
            {
                if (pNode && pNode->nNodeType && pNode->nNodeState == eNS_AVAILABLE)
                    ++nNodes;
            }
            return nNodes;
        }
        // RuffKing's names; CD2 expands them: cNetworkLODManager::Update (0x82812478) and its submanagers' Update.
        unsigned long RetCachedThrottleRate(const unsigned char nNodeID) { return m_aNodes[nNodeID].m_LinkState.dwThrottleRate; }
        unsigned int RetMessageDropQueueAvgSize(unsigned char nNodeID)
        {
            return m_aNodes[nNodeID].m_LinkState.nMessageDropQueueSizeTriggerLevel;
        }

    private:
        unsigned int m_nNetworkValid;                   // 0x4
        Node m_aNodes[16];                              // 0x8
        unsigned char m_unknown1008[0x1128 - 0x1008];
        Node *m_pLocalNode;                             // 0x1128
        Node *m_pHostNode;                              // 0x112C
        bool m_bLocalSession;                           // 0x1130

        CD2_LAYOUT_CHECKS(NetP2P, CD2_OFFSET(NetP2P, m_aNodes, 0x8) CD2_OFFSET(NetP2P, m_pLocalNode, 0x1128)
            CD2_OFFSET(NetP2P, m_bLocalSession, 0x1130))
    };

    extern NetP2P g_NetP2P;                             // CD2 0x8392A830
    extern XRNM_HANDLE g_hLocalEndpoint;                // Burn's name; CD2 0x838015CC
}

#endif // CD2_NETWORK_NETP2P_H
