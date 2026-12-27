// hkCollisionFilter: Havok's collision filter interface (physics/hkcollide/filter/hkcollisionfilter.h). RuffKing's and
// Burn's bases, in their order; RuffKing's cCustomGroupFilter has a table for each.
#ifndef HAVOK_HKCOLLISIONFILTER_H
#define HAVOK_HKCOLLISIONFILTER_H

#include "Havok/hkCollidableCollidableFilter.h"
#include "Havok/hkRayCollidableFilter.h"
#include "Havok/hkRayShapeCollectionFilter.h"
#include "Havok/hkReferencedObject.h"
#include "Havok/hkShapeCollectionFilter.h"

class hkCollisionFilter : public hkReferencedObject,
                          public hkCollidableCollidableFilter,
                          public hkShapeCollectionFilter,
                          public hkRayShapeCollectionFilter,
                          public hkRayCollidableFilter
{
public:
    CD2_LAYOUT_CHECKS(hkCollisionFilter, CD2_SIZE(hkCollisionFilter, 0x18))
};

#endif // HAVOK_HKCOLLISIONFILTER_H
