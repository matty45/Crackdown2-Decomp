// RPG::cRPGGlobals: the role-playing constants of RuffKing's and Burn's RPG/RPGGlobals.h, with their names and types. CD2's
// object is 0x8384C7A8 and has Burn's layout: cRPGGlobalsInterface::HandleAttributes (0x82754278) fills the eight effect
// damages from 0x8, the priorities from 0x5C, the point-at times from 0xD8 and the orb arrays (five bools or floats each) at
// Burn's offsets, and the next variable follows at 0x1A8.
#ifndef RPG_CRPGGLOBALS_H
#define RPG_CRPGGLOBALS_H

#include "cd2/layout.h"

namespace RPG
{
    class cRPGGlobals
    {
    public:
        cRPGGlobals();

        float m_fSkillTimeScale;                    // 0x0
        float m_afEffectDamage[8];                  // 0x4
        float m_afEffectPeriod[8];                  // 0x24
        float m_fRegularTargetingDistance;          // 0x44
        float m_fOnscreenTargetLapseRadius;         // 0x48
        float m_fConePosition;                      // 0x4C
        float m_fTargetingDistanceRate2Dand3D;      // 0x50
        float m_fTargetingDistanceCurveRate2Dand3D; // 0x54
        unsigned int m_nTargetingPriorities[31];    // 0x58
        unsigned int m_nTargetingPointAtTime[31];   // 0xD4
        float m_fFieldOfViewAngle;                  // 0x150
        unsigned int m_nSubtargetObscuredTime;      // 0x154
        float m_fExplosivePropCloseDistanceSq;      // 0x158
        bool m_bOrbPingEnabledAgility[5];           // 0x15C
        bool m_bOrbPingEnabledHidden[5];            // 0x161
        bool m_bOrbPingEnabledOnline[5];            // 0x166
        float m_fOrbPingRange[5];                   // 0x16C
        float m_fOrbPingCooldown[5];                // 0x180
        float m_fOrbPingDuration[5];                // 0x194

        CD2_LAYOUT_CHECKS(cRPGGlobals,
            CD2_SIZE(cRPGGlobals, 0x1A8)
            CD2_OFFSET(cRPGGlobals, m_fRegularTargetingDistance, 0x44)
            CD2_OFFSET(cRPGGlobals, m_nTargetingPriorities, 0x58)
            CD2_OFFSET(cRPGGlobals, m_nTargetingPointAtTime, 0xD4)
            CD2_OFFSET(cRPGGlobals, m_fFieldOfViewAngle, 0x150)
            CD2_OFFSET(cRPGGlobals, m_bOrbPingEnabledAgility, 0x15C)
            CD2_OFFSET(cRPGGlobals, m_fOrbPingRange, 0x16C)
            CD2_OFFSET(cRPGGlobals, m_fOrbPingDuration, 0x194))
    };

    extern cRPGGlobals G_RPGGlobals; // CD2 0x8384C7A8
}

#endif // RPG_CRPGGLOBALS_H
