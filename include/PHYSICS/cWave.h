// PHYSICS::cWave (Crackdown 2): RuffKing's class (Physics/cWave.h), all static. Only what the water profile needs is
// declared. The members are at 0x83800DE4, 0x83800DE8 and 0x83800DEC, in RuffKing's order.
#ifndef PHYSICS_CWAVE_H
#define PHYSICS_CWAVE_H

#include "PHYSICS/cWaterCinfo.h"

namespace PHYSICS
{
    class cWave
    {
    public:
        static float m_fTimePeriod;
        static float m_fPosTimePeriod;
        static float m_fFrequencyMultiplier;

        static void Setup(cWaterCinfo &Info);
    };
}

#endif // PHYSICS_CWAVE_H
