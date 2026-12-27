// hkShapeCollectionFilter: one of the interfaces Havok's hkCollisionFilter is made of (physics/hkcollide/filter/hkcollisionfilter.h).
// RuffKing's and Burn's declaration: one pure virtual and a virtual destructor.
#ifndef HAVOK_HKSHAPECOLLECTIONFILTER_H
#define HAVOK_HKSHAPECOLLECTIONFILTER_H

#include "cd2/layout.h"
#include "Havok/hkBool.h"

class hkCdBody;
class hkShapeCollection;
struct hkCollisionInput;

class hkShapeCollectionFilter
{
public:
    virtual hkBool isCollisionEnabled(const hkCollisionInput &input, const hkCdBody &a, const hkCdBody &b,
        const hkShapeCollection &bCollection, unsigned int bKey) const = 0;
    virtual ~hkShapeCollectionFilter();

    CD2_LAYOUT_CHECKS(hkShapeCollectionFilter, CD2_SIZE(hkShapeCollectionFilter, 4))
};

#endif // HAVOK_HKSHAPECOLLECTIONFILTER_H
