// GangManager::tPedestrian: a character type and its probability at one enforcer level.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TPEDESTRIAN_H
#define GANGMANAGER_TPEDESTRIAN_H
#include "cd2/layout.h"

namespace GangManager
{
    struct tNPCData;

    struct tPedestrian
    {
        tNPCData *pData;
        unsigned char nAccProbability;
        float fProbability;

        CD2_LAYOUT_CHECKS(tPedestrian,
            CD2_SIZE(tPedestrian, 0xC))
    };
}

#endif
