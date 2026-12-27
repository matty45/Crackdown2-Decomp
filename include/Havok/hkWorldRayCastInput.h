// hkWorldRayCastInput: Havok's description of a ray to cast against a world. RuffKing's and Burn's names and layout; CD2
// 0x82693928 fills every member.
#ifndef HAVOK_HKWORLDRAYCASTINPUT_H
#define HAVOK_HKWORLDRAYCASTINPUT_H

#include "cd2/layout.h"
#include "Havok/hkBool.h"
#include "Havok/hkVector4.h"

struct hkWorldRayCastInput
{
    hkWorldRayCastInput() : m_enableShapeCollectionFilter(false), m_filterInfo(0) {}

    hkVector4 m_from;                     // 0x0
    hkVector4 m_to;                       // 0x10
    hkBool m_enableShapeCollectionFilter; // 0x20
    unsigned int m_filterInfo;            // 0x24

    CD2_LAYOUT_CHECKS(hkWorldRayCastInput,
        CD2_SIZE(hkWorldRayCastInput, 0x30)
        CD2_OFFSET(hkWorldRayCastInput, m_to, 0x10)
        CD2_OFFSET(hkWorldRayCastInput, m_enableShapeCollectionFilter, 0x20)
        CD2_OFFSET(hkWorldRayCastInput, m_filterInfo, 0x24))
};

#endif // HAVOK_HKWORLDRAYCASTINPUT_H
