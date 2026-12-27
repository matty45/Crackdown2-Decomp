// RuffKing's Network::Throttler (Network/NetThrottler.h): how often each node is sent the replicated objects' packets.
#ifndef CD2_NETWORK_NETTHROTTLER_H
#define CD2_NETWORK_NETTHROTTLER_H

#include "cd2/layout.h"

namespace Network
{
    class Throttler
    {
    public:
        typedef unsigned char NodeID;
        Throttler();
        // RuffKing's (out of line there, 0x829D7000); CD2 expands it into cNetworkLODManager::Update (0x82812478).
        bool ShouldLet(const NodeID id) { return m_aNodeInfo[id].bShouldLet; }
        static Throttler &It();                         // CD2 0x82399748

    private:
        struct tNodeInfo
        {
            bool bShouldLet;                            // 0x0
            bool bRunning15Hz;                          // 0x1
        };
        bool m_enabled;                                 // 0x0
        unsigned long long m_counter;                   // 0x8
        tNodeInfo m_aNodeInfo[16];                      // 0x10

        CD2_LAYOUT_CHECKS(Throttler, CD2_SIZE(Throttler, 0x30) CD2_OFFSET(Throttler, m_aNodeInfo, 0x10))
    };
}

#endif // CD2_NETWORK_NETTHROTTLER_H
