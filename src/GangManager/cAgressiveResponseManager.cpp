// GangManager/cAgressiveResponseManager.cpp: Burn's and RuffKing's file of that name. Only the zone lookup, which
// cMission::SetAssociatedZonesEnabled needs in its link, is written yet.
#include "GangManager/cAgressiveResponseManager.h"
#include "GangManager/tARZoneData.h"

namespace GangManager
{
    // CD2 0x82671040.
    tARZoneData *cAgressiveResponseManager::RetZoneDataForGuid(RWS::RWSGUID guid)
    {
        for (unsigned int nGang = 0; nGang < 6; ++nGang)
        {
            if (m_aNumZonesPerGangType[nGang])
            {
                for (unsigned int i = 0; i < m_aNumZonesPerGangType[nGang]; ++i)
                {
                    if (m_apARZoneData[nGang][i].m_GUID == guid)
                        return &m_apARZoneData[nGang][i];
                }
            }
        }
        return 0;
    }
}
