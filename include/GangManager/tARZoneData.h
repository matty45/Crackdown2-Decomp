// GangManager::tARZoneData (Crackdown 2): an aggressive-response zone, RuffKing's GangManagerTypes.h layout. CD2 agrees
// on the 0xC0-byte stride (cAgressiveResponseManager::RetZoneDataForGuid, 0x82671040, steps 192 bytes and compares
// m_GUID at +0x38) and on m_bEnabled/m_nEnabledLinks at +0xAC/+0xB0 (cMission::SetAssociatedZonesEnabled, 0x8245A390).
// RuffKing's link count is unsigned; CD2 tests its decrement with a signed compare (subic., bgt), so it is an int here.
#ifndef GANGMANAGER_TARZONEDATA_H
#define GANGMANAGER_TARZONEDATA_H

#include <vectorintrinsics.h>
#include "rws/attributes.h"
#include "cd2/layout.h"

namespace AI { class cBeaconMission; }

namespace GangManager
{
    class cGangInfo;
    struct SPolyEdge; // RuffKing's type name; not dumped, only pointed to here.

    struct tARZoneData
    {
        __vector4 m_vMidPoint;
        cGangInfo *pGang;
        SPolyEdge *m_pEdges;
        float m_fSortingRadius;
        float m_fSortingRadiusSq;
        int m_nSortingRadiusSqInt;
        unsigned int m_nNumEdges;
        RWS::RWSGUID m_nGangGUID;
        RWS::RWSGUID m_GUID;
        char psName[100];
        bool m_bEnabled;
        int m_nEnabledLinks;
        AI::cBeaconMission *m_pBeaconMission;

        CD2_LAYOUT_CHECKS(tARZoneData,
            CD2_OFFSET(tARZoneData, m_GUID, 0x38)
            CD2_OFFSET(tARZoneData, m_bEnabled, 0xAC)
            CD2_OFFSET(tARZoneData, m_nEnabledLinks, 0xB0)
            CD2_OFFSET(tARZoneData, m_pBeaconMission, 0xB4)
            CD2_SIZE(tARZoneData, 0xC0))
    };
}

#endif
