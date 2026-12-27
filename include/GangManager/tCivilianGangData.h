// GangManager::tCivilianGangData: the civilians and traffic of a gang's territory.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TCIVILIANGANGDATA_H
#define GANGMANAGER_TCIVILIANGANGDATA_H
#include "GangManager/tNPCData.h"
#include "GangManager/tVehicleData.h"
#include "cd2/layout.h"

namespace GangManager
{
    struct tCivilianGangData
    {
        static const unsigned char nMAX_CHAR_DATA = 1;
        static const unsigned char nMAX_VEHICLE_DATA = 6;

        tNPCData aCharData[nMAX_CHAR_DATA];
        unsigned char nNumCharData;
        tVehicleData aVehicleData[nMAX_VEHICLE_DATA];
        unsigned char nNumVehicleData;
        float fDensity;

        CD2_LAYOUT_CHECKS(tCivilianGangData,
            CD2_SIZE(tCivilianGangData, 0x100))
    };
}

#endif
