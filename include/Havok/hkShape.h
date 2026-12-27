// STAND-IN: Havok shape base. Spore's hkShape inherits hkReferencedObject and adds m_userData at +8 (size 12);
// the RuffKing PDB names hkShape::getType/castRay and the reference-count base. CD2's
// cLandVehicle::CustomiseShapeReferenceFix (0x826C79E0) inlines hkReferencedObject::removeReference on an hkShape.
#ifndef HAVOK_HKSHAPE_H
#define HAVOK_HKSHAPE_H
#include "Havok/hkReferencedObject.h"
#include "Havok/hkShapeType.h"

class hkShape : public hkReferencedObject
{
public:
    // Slot 2, called through the table at +8 by CD2's cRayCast::FillInResults (0x82274678) and
    // cShapeHelper::GetMoppSubPartNumber (0x82703838). RuffKing's getAabb, getMaximumProjection, castRay and
    // castRayWithCollector follow in slots 3 to 6; nothing here calls them yet.
    virtual hkShapeType getType() const = 0;
    int m_userData; // 0x8
    CD2_LAYOUT_CHECKS(hkShape,
        CD2_SIZE(hkShape, 0xC)
        CD2_OFFSET(hkShape, m_userData, 0x8))
};
#endif
