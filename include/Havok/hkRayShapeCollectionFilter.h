// hkRayShapeCollectionFilter: one of the interfaces Havok's hkCollisionFilter is made of (physics/hkcollide/filter/hkcollisionfilter.h).
// RuffKing's and Burn's declaration: one pure virtual and a virtual destructor.
#ifndef HAVOK_HKRAYSHAPECOLLECTIONFILTER_H
#define HAVOK_HKRAYSHAPECOLLECTIONFILTER_H

#include "cd2/layout.h"
#include "Havok/hkBool.h"

class hkShapeCollection;
struct hkShapeRayCastInput;

class hkRayShapeCollectionFilter
{
public:
    virtual hkBool isCollisionEnabled(const hkShapeRayCastInput &aInput, const hkShapeCollection &bCollection,
        unsigned int bKey) const = 0;
    virtual ~hkRayShapeCollectionFilter();

    CD2_LAYOUT_CHECKS(hkRayShapeCollectionFilter, CD2_SIZE(hkRayShapeCollectionFilter, 4))
};

#endif // HAVOK_HKRAYSHAPECOLLECTIONFILTER_H
