// hkCollidableCollidableFilter: one of the interfaces Havok's hkCollisionFilter is made of (physics/hkcollide/filter/hkcollisionfilter.h).
// RuffKing's and Burn's declaration: one pure virtual, no virtual destructor.
#ifndef HAVOK_HKCOLLIDABLECOLLIDABLEFILTER_H
#define HAVOK_HKCOLLIDABLECOLLIDABLEFILTER_H

#include "cd2/layout.h"
#include "Havok/hkBool.h"

class hkCollidable;

class hkCollidableCollidableFilter
{
public:
    virtual hkBool isCollisionEnabled(const hkCollidable &a, const hkCollidable &b) const = 0;

    CD2_LAYOUT_CHECKS(hkCollidableCollidableFilter, CD2_SIZE(hkCollidableCollidableFilter, 4))
};

#endif // HAVOK_HKCOLLIDABLECOLLIDABLEFILTER_H
