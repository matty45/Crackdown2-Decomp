// hkMassProperties: Havok's own structure (hkinertiatensorcomputer.h), with RuffKing's and Burn's layout. In CD2 it fills
// cObjectModel from +0x50 to the material data at +0xA0.
#ifndef HAVOK_HKMASSPROPERTIES_H
#define HAVOK_HKMASSPROPERTIES_H

#include "cd2/layout.h"
#include "Havok/hkMatrix3.h"
#include "Havok/hkVector4.h"

struct hkMassProperties
{
    float m_volume;             // 0x0
    float m_mass;               // 0x4
    hkVector4 m_centerOfMass;   // 0x10
    hkMatrix3 m_inertiaTensor;  // 0x20

    CD2_LAYOUT_CHECKS(hkMassProperties,
        CD2_SIZE(hkMassProperties, 0x50)
        CD2_OFFSET(hkMassProperties, m_centerOfMass, 0x10)
        CD2_OFFSET(hkMassProperties, m_inertiaTensor, 0x20))
};

#endif
