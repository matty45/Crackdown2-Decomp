// hkBvTreeShape: Havok's shape that finds the children of a shape collection through a bounding volume tree. STAND-IN:
// RuffKing's and Burn's names, base and layout (0x10 bytes); the virtuals it adds are not declared. CD2's
// cShapeHelper::GetMoppSubPartNumber (0x82703838) follows the pointer at +0xC to the collection.
#ifndef HAVOK_HKBVTREESHAPE_H
#define HAVOK_HKBVTREESHAPE_H

#include "Havok/hkShape.h"

class hkShapeCollection;

class hkBvTreeShape : public hkShape
{
public:
    const hkShapeCollection *getShapeCollection() const { return m_shapeCollection; }

protected:
    const hkShapeCollection *m_shapeCollection; // 0xC

    CD2_LAYOUT_CHECKS(hkBvTreeShape,
        CD2_SIZE(hkBvTreeShape, 0x10)
        CD2_OFFSET(hkBvTreeShape, m_shapeCollection, 0xC))
};

#endif // HAVOK_HKBVTREESHAPE_H
