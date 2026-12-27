// GangManager::tVehicleData: one vehicle type of a gang and who may sit in it.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TVEHICLEDATA_H
#define GANGMANAGER_TVEHICLEDATA_H
#include "cd2/layout.h"

namespace GOM { class cObjectPrototype; }

namespace GangManager
{
    struct tNPCData;

    struct tVehicleData
    {
        static const int nMAX_OCCUPANT_TYPES = 4;

        GOM::cObjectPrototype *pPrototype;
        tNPCData *apOccupantData[nMAX_OCCUPANT_TYPES];
        unsigned char nNumOccupantTypes;
        unsigned char nNumTurretTypes;
        bool bIsFlyingVehicle;
        bool bOneManVehicle;
        bool bHasAttachedWeapons;
        GOM::cObjectPrototype *pWeapon1;
        GOM::cObjectPrototype *pWeapon2;
        float fSpeedLimit;

        CD2_LAYOUT_CHECKS(tVehicleData,
            CD2_SIZE(tVehicleData, 0x28))
    };
}

#endif
