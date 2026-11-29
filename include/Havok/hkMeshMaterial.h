// hkMeshMaterial: Havok's per-triangle mesh material, a single filter word (Havok's name and layout), the base of
// RuffKing's and Burn's PHYSICS::cCustomMaterial.
#ifndef HAVOK_HKMESHMATERIAL_H
#define HAVOK_HKMESHMATERIAL_H

#include "cd2/layout.h"

class hkMeshMaterial
{
public:
    unsigned int m_filterInfo;

    CD2_LAYOUT_CHECKS(hkMeshMaterial, CD2_SIZE(hkMeshMaterial, 4))
};

#endif // HAVOK_HKMESHMATERIAL_H
