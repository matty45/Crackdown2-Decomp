// STAND-IN: Havok shape base. Spore's hkShape inherits hkReferencedObject and adds m_userData at +8 (size 12);
// the RuffKing PDB names hkShape::getType/castRay and the reference-count base. CD2's
// cLandVehicle::CustomiseShapeReferenceFix (0x826C79E0) inlines hkReferencedObject::removeReference on an hkShape.
#ifndef HAVOK_HKSHAPE_H
#define HAVOK_HKSHAPE_H
#include "Havok/hkReferencedObject.h"

class hkShape : public hkReferencedObject
{
public:
    int m_userData; // 0x8
    CD2_LAYOUT_CHECKS(hkShape,
        CD2_SIZE(hkShape, 0xC)
        CD2_OFFSET(hkShape, m_userData, 0x8))
};
#endif
