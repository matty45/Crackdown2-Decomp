// GangManager::tARTurretTeamLevelData: a turret-vehicle team and its probability at one enforcer level.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TARTURRETTEAMLEVELDATA_H
#define GANGMANAGER_TARTURRETTEAMLEVELDATA_H
#include "cd2/layout.h"

namespace GangManager
{
    struct tAgressiveResponseTurretTeamTemplate;

    struct tARTurretTeamLevelData
    {
        tAgressiveResponseTurretTeamTemplate *pData;
        float fProbability;
        float fAccProbability;

        CD2_LAYOUT_CHECKS(tARTurretTeamLevelData,
            CD2_SIZE(tARTurretTeamLevelData, 0xC))
    };
}

#endif
