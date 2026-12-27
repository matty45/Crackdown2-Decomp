// GangManager::tVehicle: a vehicle type and its probability at one enforcer level.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TVEHICLE_H
#define GANGMANAGER_TVEHICLE_H
#include "cd2/layout.h"

namespace GangManager
{
    struct tVehicleData;

    struct tVehicle
    {
        tVehicleData *pData;
        unsigned char nAccProbability;
        float fProbability;

        CD2_LAYOUT_CHECKS(tVehicle,
            CD2_SIZE(tVehicle, 0xC))
    };
}

#endif
