// hkWorldRayCastOutput: Havok's result of a ray cast against a world. RuffKing's and Burn's names and layout. CD2
// 0x82693928 clears the collidable and tests it for a hit.
#ifndef HAVOK_HKWORLDRAYCASTOUTPUT_H
#define HAVOK_HKWORLDRAYCASTOUTPUT_H

#include "Havok/hkBool.h"
#include "Havok/hkShapeRayCastOutput.h"

class hkCollidable;

struct hkWorldRayCastOutput : public hkShapeRayCastOutput
{
    hkWorldRayCastOutput() { reset(); }
    void reset()
    {
        hkShapeRayCastOutput::reset();
        m_rootCollidable = 0;
    }
    hkBool hasHit() const { return m_rootCollidable != 0; }

    const hkCollidable *m_rootCollidable; // 0x20

    CD2_LAYOUT_CHECKS(hkWorldRayCastOutput,
        CD2_SIZE(hkWorldRayCastOutput, 0x30)
        CD2_OFFSET(hkWorldRayCastOutput, m_rootCollidable, 0x20))
};

#endif // HAVOK_HKWORLDRAYCASTOUTPUT_H
