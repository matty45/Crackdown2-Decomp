// PHYSICS::cColData: a loaded collision resource, the static environment's or an object's. RuffKing's names and layout
// (0xC bytes). CD2's cBodyPrototype::IsValidCollisionData (0x826846A0) tests the pointer at +8 of the object stored at
// cBodyPrototype+0x1E0; cRayCast::FillInResults (0x82274678) reads the environment's materials through it.
#ifndef PHYSICS_CCOLDATA_H
#define PHYSICS_CCOLDATA_H

#include "cd2/layout.h"

namespace PHYSICS
{
    struct tEnvData;
    struct tObjDataStruct;

    class cColData
    {
    public:
        // The name RuffKing's assertion text gives ("pColData->RetEnvPtr()").
        tEnvData *RetEnvPtr() { return m_pEnvData; }

        int m_eCollisionType; // 0x0, RuffKing's cHeader::etFileType
        void *m_pRawColData;  // 0x4
        union
        {
            tEnvData *m_pEnvData;       // 0x8
            tObjDataStruct *m_pObjData; // 0x8
        };

        CD2_LAYOUT_CHECKS(cColData,
            CD2_SIZE(cColData, 0xC)
            CD2_OFFSET(cColData, m_pEnvData, 8))
    };
}

#endif // PHYSICS_CCOLDATA_H
