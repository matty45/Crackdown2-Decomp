// hkShapeCollection: Havok's base of the shapes made of many child shapes. STAND-IN: RuffKing's and Burn's names, base and
// layout (0x10 bytes); the virtuals it adds are not declared. CD2 reaches it through hkBvTreeShape.
#ifndef HAVOK_HKSHAPECOLLECTION_H
#define HAVOK_HKSHAPECOLLECTION_H

#include "Havok/hkBool.h"
#include "Havok/hkShape.h"

class hkShapeCollection : public hkShape
{
public:
    hkBool m_disableWelding; // 0xC

    CD2_LAYOUT_CHECKS(hkShapeCollection,
        CD2_SIZE(hkShapeCollection, 0x10)
        CD2_OFFSET(hkShapeCollection, m_disableWelding, 0xC))
};

#endif // HAVOK_HKSHAPECOLLECTION_H
