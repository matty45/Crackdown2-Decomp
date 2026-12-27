// hkShapeRayCastOutput: Havok's result of a ray cast against a shape. RuffKing's and Burn's names and layout. CD2
// 0x82693928 builds one in place: the hit fraction starts at 1.
#ifndef HAVOK_HKSHAPERAYCASTOUTPUT_H
#define HAVOK_HKSHAPERAYCASTOUTPUT_H

#include "cd2/layout.h"
#include "Havok/hkVector4.h"

struct hkShapeRayCastOutput
{
    hkShapeRayCastOutput() { reset(); }
    void reset() { m_hitFraction = 1.0f; }

    hkVector4 m_normal;      // 0x0
    unsigned int m_shapeKey; // 0x10
    float m_hitFraction;     // 0x14

    CD2_LAYOUT_CHECKS(hkShapeRayCastOutput,
        CD2_SIZE(hkShapeRayCastOutput, 0x20)
        CD2_OFFSET(hkShapeRayCastOutput, m_shapeKey, 0x10)
        CD2_OFFSET(hkShapeRayCastOutput, m_hitFraction, 0x14))
};

#endif // HAVOK_HKSHAPERAYCASTOUTPUT_H
