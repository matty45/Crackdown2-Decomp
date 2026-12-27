// hkMeshShape: Havok's triangle mesh shape. STAND-IN: RuffKing's and Burn's names, base and layout (0x40 bytes); its virtuals
// and the type of its subparts are not modelled. CD2's cShapeHelper::GetMoppSubPartNumber (0x82703838) reads the number of
// bits that a shape key uses for the subpart index at +0x20, as RuffKing's does.
#ifndef HAVOK_HKMESHSHAPE_H
#define HAVOK_HKMESHSHAPE_H

#include "Havok/hkArray.h"
#include "Havok/hkShapeCollection.h"
#include "Havok/hkVector4.h"

class hkMeshShape : public hkShapeCollection
{
public:
    struct Subpart;

    // The name RuffKing's assertion text gives ("meshShape->getNumBitsForSubpartIndex() == 12").
    int getNumBitsForSubpartIndex() const { return m_numBitsForSubpartIndex; }

protected:
    hkVector4 m_scaling;            // 0x10
    int m_numBitsForSubpartIndex;   // 0x20
    hkArray<Subpart> m_subparts;    // 0x24
    float m_radius;                 // 0x30

    CD2_LAYOUT_CHECKS(hkMeshShape,
        CD2_SIZE(hkMeshShape, 0x40)
        CD2_OFFSET(hkMeshShape, m_numBitsForSubpartIndex, 0x20)
        CD2_OFFSET(hkMeshShape, m_radius, 0x30))
};

#endif // HAVOK_HKMESHSHAPE_H
