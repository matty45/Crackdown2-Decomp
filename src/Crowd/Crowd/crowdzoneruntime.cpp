// src/Crowd/Crowd/crowdzoneruntime.cpp
//
// Partial crowdzoneruntime object (RuffKing's name for it, and for everything here). Only what
// AI::cBeaconMission::SetBeaconZones (0x82467D80) calls is here: the registers CD2 keeps across the two calls show that
// the compiler knew both bodies.

#include "Crowd/cCrowdZoneRuntime.h"

cCrowdZoneRuntime *CrowdZoneFindZone(const RWS::RWSGUID &ZoneGuid)
{
    for (unsigned int i = 0, nNumZones = gCrowdZonesVector.size(); i < nNumZones; ++i)
    {
        cCrowdZoneRuntime *pZone = gCrowdZonesVector[i];
        if (pZone->m_Guid == ZoneGuid)
            return pZone;
    }
    return 0;
}

void cCrowdZoneRuntime::SetZoneNextDensity(int numDaysPassed, int totalDays)
{
    if (numDaysPassed < -10)
    {
        // The special values cBeaconMission's Load passes on for its last phases; RuffKing has the same three.
        switch (numDaysPassed)
        {
        case -13:
            SetBeaconMissionNextFreakDensity(0.0f);
            break;
        case -12:
            SetBeaconMissionNextNightCivDensity(1.0f);
            break;
        case -11:
            SetBeaconMissionNextNightCivDensity(0.0f);
            SetBeaconMissionNextFreakDensity(1.0f);
            break;
        }
        return;
    }

    if (numDaysPassed < 1)
        numDaysPassed = 1;
    m_percentageIncrement = 1.0f / static_cast<float>(totalDays);
    float fDensity = (static_cast<float>(numDaysPassed) - 1.0f) * m_percentageIncrement;
    if (fDensity < 0.0f)
        fDensity = 0.0f;
    else if (fDensity > 0.66f)
        fDensity = 0.66f;
    float fNightCivDensity = 0.0f;
    if (numDaysPassed == 1)
        fNightCivDensity = 1.0f;
    SetBeaconMissionNextCurrentDensity(fDensity, fNightCivDensity);
}
