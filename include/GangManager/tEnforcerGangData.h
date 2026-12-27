// GangManager::tEnforcerGangData: a gang's enforcers, their vehicles and what each response level sends.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TENFORCERGANGDATA_H
#define GANGMANAGER_TENFORCERGANGDATA_H
#include "GangManager/tARTurretTeamLevelData.h"
#include "GangManager/tNPCData.h"
#include "GangManager/tPedestrian.h"
#include "GangManager/tVehicle.h"
#include "GangManager/tVehicleData.h"
#include "cd2/layout.h"

namespace GangManager
{
    struct tAgressiveResponseTurretTeamTemplate;

    struct tEnforcerGangData
    {
        static const unsigned char nMAX_CHAR_DATA = 10;
        static const unsigned char nMAX_VEHICLE_DATA = 15;
        static const unsigned char nMAX_TURRET_TEMPLATES = 4;
        static const unsigned char nNUM_ENFORCER_LEVELS = 6;

        struct tEnforcerLevelData
        {
            static const unsigned char nMAX_ENF_PED = 9;
            static const unsigned char nMAX_ENF_VEHICLE = 15;
            static const unsigned char nMAX_ENF_TURRET_TEAMS = 3;

            tPedestrian aPed[nMAX_ENF_PED];
            unsigned char nNumPeds;
            tVehicle aVehicle[nMAX_ENF_VEHICLE];
            unsigned char nNumVehicles;
            tARTurretTeamLevelData aTurretTeams[nMAX_ENF_TURRET_TEAMS];
            unsigned char nNumTurretTeamTemplates;
        };

        tNPCData aCharData[nMAX_CHAR_DATA];
        unsigned char nNumCharData;
        tVehicleData aVehicleData[nMAX_VEHICLE_DATA];
        unsigned char nNumVehicleData;
        tAgressiveResponseTurretTeamTemplate *aTurretTeamTemplates[nMAX_TURRET_TEMPLATES];
        unsigned char nNumTurretTeamTemplateData;
        tEnforcerLevelData aLevelInfo[nNUM_ENFORCER_LEVELS];
        float fTrafficDensity;

        CD2_LAYOUT_CHECKS(tEnforcerGangData,
            CD2_SIZE(tEnforcerGangData, 0xA80))
    };
}

#endif
