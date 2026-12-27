// hkAabb: Havok's axis-aligned bounding box. CD2's cVehicle::GetLocalAABB/GetWorldAABB copies it as two
// 16-byte vectors (lvx128/stvx128 at +0 and +0x10), so it holds an hkVector4 minimum and maximum, in that order.
#ifndef HAVOK_HKAABB_H
#define HAVOK_HKAABB_H

#include "cd2/layout.h"
#include "Havok/hkVector4.h"

class hkAabb
{
public:
    // Havok's two constructors.
    hkAabb() {}
    hkAabb(const hkVector4 &min, const hkVector4 &max) : m_min(min), m_max(max) {}

    hkVector4 m_min;
    hkVector4 m_max;

    CD2_LAYOUT_CHECKS(hkAabb,
        CD2_SIZE(hkAabb, 0x20))
};

#endif // HAVOK_HKAABB_H
