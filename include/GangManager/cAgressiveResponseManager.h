// GangManager::cAgressiveResponseManager (Crackdown 2): STAND-IN for the zone lookup only. Names and signatures from
// RuffKing's cAgressiveResponseManager.h (base: private RWS::CEventHandler). CD2's singleton pointer is 0x83800D80:
// cMission::SetAssociatedZonesEnabled (0x8245A390) loads it directly (so the accessor is inline in CD2) and passes it,
// with a GUID by value in r4/r5, to 0x82671040, which scans the zone arrays for the tARZoneData whose m_GUID matches.
// The two arrays keep Burn's names; the members before them are not modelled.
#ifndef GANGMANAGER_CAGRESSIVERESPONSEMANAGER_H
#define GANGMANAGER_CAGRESSIVERESPONSEMANAGER_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "rws/eventhandler.h"

namespace GangManager
{
    struct tARZoneData;

    class cAgressiveResponseManager : private RWS::CEventHandler
    {
    public:
        tARZoneData *RetZoneDataForGuid(RWS::RWSGUID);
        static cAgressiveResponseManager *RetAgressiveResponseManager() { return g_pAgressiveResponseManager; }
    private:
        static cAgressiveResponseManager *g_pAgressiveResponseManager;

        unsigned char m_unmodelled4[0x138C - 0x4];
        tARZoneData *m_apARZoneData[6];
        unsigned int m_aNumZonesPerGangType[6];

        CD2_LAYOUT_CHECKS(cAgressiveResponseManager,
            CD2_OFFSET(cAgressiveResponseManager, m_apARZoneData, 0x138C)
            CD2_OFFSET(cAgressiveResponseManager, m_aNumZonesPerGangType, 0x13A4))
    };
}

#endif
