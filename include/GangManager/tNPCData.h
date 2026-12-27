// GangManager::tNPCData: one character type of a gang.
// Burn's layout. CD2's evidence is the size of the whole population block around it: cGangInfo's constructor (0x826779A8)
// clears 0x100 bytes for each tCivilianGangData and 0xA80 for each tEnforcerGangData, Burn's sizes exactly.
#ifndef GANGMANAGER_TNPCDATA_H
#define GANGMANAGER_TNPCDATA_H
#include "cd2/layout.h"

namespace GOM { class cObjectPrototype; }

namespace GangManager
{
    struct tNPCData
    {
        GOM::cObjectPrototype *pPrototype;

        CD2_LAYOUT_CHECKS(tNPCData,
            CD2_SIZE(tNPCData, 0x4))
    };
}

#endif
