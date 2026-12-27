// RuffKing's cNetworkLODSubManager.h: the replicated objects of one network node, in ten lists by level of detail, each of
// which is sent so many times a second. Names, order and offsets are RuffKing's (the same in CD2: 0x82812338, which
// constructs sixteen of 0xD4 bytes).
#ifndef CD2_NETWORK_CNETWORKLODSUBMANAGER_H
#define CD2_NETWORK_CNETWORKLODSUBMANAGER_H

#include "cd2/layout.h"

class cReplicatedClass;

namespace Network
{
    class cLODList
    {
    public:
        cLODList();
        // RuffKing's (out of line there); CD2 expands it into cNetworkLODManager's constructor (0x82812338).
        void Init(int nNodeID)
        {
            m_pHead = 0;
            m_nNodeID = nNodeID;
            m_nItems = 0;
        }
        void ProcessNextItem();
        void AddToList(cReplicatedClass *pObject);
        void RemoveFromList(cReplicatedClass *pObject);

        cReplicatedClass *m_pHead;                      // 0x0
        int m_nItems;                                   // 0x4
        int m_nItemsToProcessThisFrame;                 // 0x8
        float m_fFraction;                              // 0xC

    protected:
        int m_nNodeID;                                  // 0x10

        CD2_LAYOUT_CHECKS(cLODList, CD2_SIZE(cLODList, 0x14) CD2_OFFSET(cLODList, m_nNodeID, 0x10))
    };

    class cNetworkLODSubManager
    {
    public:
        // Both out of line in RuffKing (0x829A4650, 0x829A3D60) and Burn; CD2 expands both into cNetworkLODManager's
        // constructor (0x82812338).
        cNetworkLODSubManager();
        void Init(int NodeID, bool bReplay);
        void PreUpdate(bool bForceInit);
        int Update(float dt);
        // RuffKing's (out of line there, 0x829A46A8); CD2 expands it into cReplicationManager's
        // UnRegisterReplicatedClass (0x82814AB0).
        void UnregisterObject(cReplicatedClass *pObject);
        // RuffKing's name, an inline there.
        bool IsReplayManager() { return m_bReplay; }

        bool m_bReplay;                                 // 0x0
        int m_nNodeID;                                  // 0x4
        cLODList m_LODLists[10];                        // 0x8
        float m_fThrottleBalance;                       // 0xD0
        static float ms_fMinThrottleLevel;              // CD2 0x8380155C

        CD2_LAYOUT_CHECKS(cNetworkLODSubManager, CD2_SIZE(cNetworkLODSubManager, 0xD4)
            CD2_OFFSET(cNetworkLODSubManager, m_fThrottleBalance, 0xD0))
    };
}

#endif // CD2_NETWORK_CNETWORKLODSUBMANAGER_H
