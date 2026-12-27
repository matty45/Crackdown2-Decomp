// RuffKing's cNetworkLODManager.h: the sixteen nodes' LOD submanagers. CD2 0x83900400 (its constructor 0x82812338).
#ifndef CD2_NETWORK_CNETWORKLODMANAGER_H
#define CD2_NETWORK_CNETWORKLODMANAGER_H

#include "network/cNetworkLODSubManager.h"

namespace Network
{
    class cNetworkLODManager
    {
    public:
        cNetworkLODManager();
        void Update(float dt);
        // Burn's (0x82C71EA8; RuffKing has neither it nor the scalars); CD2 expands it into Update (0x82812478).
        void UpdateDynamicLODForNode(unsigned int nNodeID);
        // RuffKing's (out of line there, 0x829A3660); CD2 expands it into cReplicationManager's
        // UnRegisterReplicatedClass (0x82814AB0).
        void UnregisterObject(cReplicatedClass *pObject);
        void UpdateLOD(cReplicatedClass *pRepClass, unsigned int nNodeID, cNetworkLODSubManager *pSubMan, bool bForceInit);

    protected:
        cNetworkLODSubManager m_SubManager[16];         // 0x0
        float m_fDynamicLODScalars[16];                 // 0xD40

        CD2_LAYOUT_CHECKS(cNetworkLODManager, CD2_SIZE(cNetworkLODManager, 0xD80)
            CD2_OFFSET(cNetworkLODManager, m_fDynamicLODScalars, 0xD40))
    };

    extern cNetworkLODManager g_LODManager;             // CD2 0x83900400
}

#endif // CD2_NETWORK_CNETWORKLODMANAGER_H
