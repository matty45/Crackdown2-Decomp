// PHYSICS::cColData: STAND-IN. CD2's cBodyPrototype::IsValidCollisionData (0x826846A0) tests the word at +8 of the
// object stored at cBodyPrototype+0x1E0; the rest of the layout and the complete size are not recovered.
#ifndef PHYSICS_CCOLDATA_H
#define PHYSICS_CCOLDATA_H

#include "cd2/layout.h"

namespace PHYSICS
{
    class cColData
    {
    public:
        unsigned char m_unmodelled0[8];
        unsigned int m_word8; // descriptive name ours: the word the prototype's validity test checks

        CD2_LAYOUT_CHECKS(cColData,
            CD2_OFFSET(cColData, m_word8, 8))
    };
}

#endif // PHYSICS_CCOLDATA_H
