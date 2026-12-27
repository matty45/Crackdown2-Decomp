// hkRayCollidableFilter: one of the interfaces Havok's hkCollisionFilter is made of (physics/hkcollide/filter/hkcollisionfilter.h).
// RuffKing's and Burn's declaration: one pure virtual, no virtual destructor.
#ifndef HAVOK_HKRAYCOLLIDABLEFILTER_H
#define HAVOK_HKRAYCOLLIDABLEFILTER_H

#include "cd2/layout.h"
#include "Havok/hkBool.h"

class hkCollidable;
struct hkWorldRayCastInput;

class hkRayCollidableFilter
{
public:
    virtual hkBool isCollisionEnabled(const hkWorldRayCastInput &aInput, const hkCollidable &collidableB) const = 0;

    CD2_LAYOUT_CHECKS(hkRayCollidableFilter, CD2_SIZE(hkRayCollidableFilter, 4))
};

#endif // HAVOK_HKRAYCOLLIDABLEFILTER_H
