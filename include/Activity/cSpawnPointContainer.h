// Activity::cSpawnPointContainer (Crackdown 2): the grid of the world's spawn points, and the table that finds one by its
// ID. STAND-IN: only the members and the one function CD2's matched code uses. Names and layout from RuffKing and Burn
// (ActivityManager/WorldMap/cSpawnPointContainer.h; both agree); CD2 confirms the table's place at +0xF21C
// (cProp::ProcessTermMsg, 0x82729B58).
#ifndef ACTIVITY_CSPAWNPOINTCONTAINER_H
#define ACTIVITY_CSPAWNPOINTCONTAINER_H

#include "cd2/layout.h"
#include "network/NetObjectID.h"

namespace Activity
{
    class cSpawnPointBase;

    class cSpawnPointContainer
    {
    public:
        struct tGridCell
        {
            cSpawnPointBase **apSpawnPoint;     // 0x0
            unsigned char nNumSpawnPoints;      // 0x4
        };

        // Out of line in RuffKing; CD2 expands it into cProp::ProcessTermMsg (0x82729B58).
        cSpawnPointBase *FindSpawnPointByID(unsigned int nUniqueID)
        {
            return static_cast<cSpawnPointBase *>(m_SpawnPointIDHash.Find(nUniqueID));
        }

    private:
        struct tCellRegion
        {
            unsigned char nCellX;               // 0x0
            unsigned char nCellY;               // 0x1
            unsigned char nCellMinX;            // 0x2
            unsigned char nCellMinY;            // 0x3
            unsigned char nCellMaxX;            // 0x4
            unsigned char nCellMaxY;            // 0x5
        };

        tGridCell m_ap2DGrid[88][88];           // 0x0
        tCellRegion m_aAVRegions[3];            // 0xF200
        unsigned char m_nAVCellDelta;           // 0xF212
        float m_fXPosToXCell;                   // 0xF214
        float m_fYPosToYCell;                   // 0xF218
        CNetHashTable m_SpawnPointIDHash;       // 0xF21C

        CD2_LAYOUT_CHECKS(cSpawnPointContainer,
            CD2_OFFSET(cSpawnPointContainer, m_aAVRegions, 0xF200)
            CD2_OFFSET(cSpawnPointContainer, m_SpawnPointIDHash, 0xF21C))
    };

    extern cSpawnPointContainer *g_pSpawnPointContainer; // CD2 0x83800950
}

#endif // ACTIVITY_CSPAWNPOINTCONTAINER_H
