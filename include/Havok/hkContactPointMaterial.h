// hkContactPointMaterial: Havok's per-contact material. Layout and names from RuffKing's Havok headers; the friction is
// fixed point with eight fraction bits (getFriction8_8 there), which CD2 0x82707D70 confirms: it stores 0xA00 at +4.
#ifndef HAVOK_HKCONTACTPOINTMATERIAL_H
#define HAVOK_HKCONTACTPOINTMATERIAL_H

#include "cd2/layout.h"

class hkContactPointMaterial
{
public:
    void setFriction(float friction) { m_friction = (unsigned short)(friction * 256.0f); }

protected:
    void *m_userData;                       // 0x0
    unsigned short m_friction;              // 0x4
    unsigned char m_restitution;            // 0x6
public:
    unsigned char m_flags;                  // 0x7

    CD2_LAYOUT_CHECKS(hkContactPointMaterial,
        CD2_SIZE(hkContactPointMaterial, 0x8)
        CD2_OFFSET(hkContactPointMaterial, m_friction, 0x4))
};

#endif // HAVOK_HKCONTACTPOINTMATERIAL_H
