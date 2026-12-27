// cCrowdZoneRuntime (Crackdown 2): STAND-IN from RuffKing's crowdZoneRuntime.h. CD2's CrowdZoneFindZone (0x825F39F0)
// compares the GUID at +4, SetZoneNextDensity (0x825F48C8) reads the type at 0 and writes the densities at 0x24, 0x28
// and 0x34 and the flag at 0x9C, and cBeaconMission::SetBeaconZones (0x82467D80) stores the mission at 0xC0: all
// RuffKing's offsets, so its layout is kept; the members between are not checked against CD2.
#ifndef CROWD_CCROWDZONERUNTIME_H
#define CROWD_CCROWDZONERUNTIME_H

#include "cd2/layout.h"
#include "fun_runtime/vector.h"
#include "rws/attributes.h"

namespace AI
{
    class cBeaconMission;
}

class cCrowdZoneRuntime
{
public:
    // RuffKing nests this in AI::cCrowdZoneArea, which is not modelled.
    enum eZoneType
    {
        eZone_Day = 0,
        eZone_Night,
        eZone_24Hour,
        eZone_FreakLair,
        eZone_NumTypes
    };

    void SetZoneNextDensity(int numDaysPassed, int totalDays); // CD2 0x825F48C8
    void SetBeaconMissionNextNightCivDensity(float density);
    void SetBeaconMissionNextFreakDensity(float density);
    void SetBeaconMissionNextCurrentDensity(float density, float nightCivDensity);
    // RuffKing's; inline in CD2 (SetBeaconZones stores the mission in place).
    void SetLinkedBeaconMission(AI::cBeaconMission *pMission) { m_pLinkedBeaconMission = pMission; }

    eZoneType m_zoneType;                           // 0x00
    RWS::RWSGUID m_Guid;                            // 0x04
    char *m_pName;                                  // 0x14
    unsigned int m_zoneID;                          // 0x18
    float m_originalDensity;                        // 0x1C
    float m_currentDensity;                         // 0x20
    float m_nextCurrentDensity;                     // 0x24
    float m_percentageIncrement;                    // 0x28
    float m_originalNightDensity;                   // 0x2C
    float m_currentNightDensity;                    // 0x30
    float m_nextCurrentNightDensity;                // 0x34
    unsigned char m_unmodelled38[0x9C - 0x38];
    bool m_alteredByBeacon;                         // 0x9C
    bool m_alteredByNetwork;                        // 0x9D
    unsigned char m_unmodelled9E[0xC0 - 0x9E];
    AI::cBeaconMission *m_pLinkedBeaconMission;     // 0xC0

    CD2_LAYOUT_CHECKS(cCrowdZoneRuntime,
        CD2_OFFSET(cCrowdZoneRuntime, m_Guid, 0x04)
        CD2_OFFSET(cCrowdZoneRuntime, m_nextCurrentDensity, 0x24)
        CD2_OFFSET(cCrowdZoneRuntime, m_percentageIncrement, 0x28)
        CD2_OFFSET(cCrowdZoneRuntime, m_nextCurrentNightDensity, 0x34)
        CD2_OFFSET(cCrowdZoneRuntime, m_alteredByBeacon, 0x9C)
        CD2_OFFSET(cCrowdZoneRuntime, m_pLinkedBeaconMission, 0xC0))
};

// RuffKing has these three out of line, with an assertion on each value. CD2 expands them in SetZoneNextDensity and keeps
// no copies of them, while it calls CrowdZoneFindZone, which is no longer than their expansion: so they are inline here.
inline void cCrowdZoneRuntime::SetBeaconMissionNextNightCivDensity(float density)
{
    if (m_zoneType == eZone_24Hour)
    {
        m_nextCurrentNightDensity = density;
        m_alteredByBeacon = true;
        m_nextCurrentDensity = 1.0f;
    }
}

inline void cCrowdZoneRuntime::SetBeaconMissionNextFreakDensity(float density)
{
    if (m_zoneType == eZone_24Hour)
        return;
    if (m_zoneType == eZone_Night || m_zoneType == eZone_FreakLair)
    {
        m_nextCurrentDensity = density;
        m_alteredByBeacon = true;
        m_nextCurrentNightDensity = 1.0f;
    }
}

inline void cCrowdZoneRuntime::SetBeaconMissionNextCurrentDensity(float density, float nightCivDensity)
{
    if (m_zoneType == eZone_24Hour)
    {
        m_nextCurrentNightDensity = nightCivDensity;
        m_alteredByBeacon = true;
        m_nextCurrentDensity = 1.0f;
    }
    else if (m_zoneType == eZone_Night || m_zoneType == eZone_FreakLair)
    {
        m_nextCurrentDensity = density;
        m_alteredByBeacon = true;
        m_nextCurrentNightDensity = 1.0f;
    }
}

extern Fun_Runtime::cVector<cCrowdZoneRuntime *> gCrowdZonesVector; // CD2 0x8382F6BC

cCrowdZoneRuntime *CrowdZoneFindZone(const RWS::RWSGUID &ZoneGuid); // CD2 0x825F39F0

#endif // CROWD_CCROWDZONERUNTIME_H
