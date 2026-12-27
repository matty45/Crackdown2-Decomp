// PHYSICS::tEnvData: the collision data of a piece of the static environment. STAND-IN: RuffKing's names and layout up to
// m_pMoppShape; the rest and the size are not modelled. CD2's cRayCast::FillInResults (0x82274678) takes a material of 12
// bytes from the array at +0x18.
#ifndef PHYSICS_TENVDATA_H
#define PHYSICS_TENVDATA_H

#include "cd2/layout.h"
#include "Havok/hkVector4.h"

class hkMoppBvTreeShape;
class hkMoppCode;

namespace PHYSICS
{
    class cCustomMaterial;
    struct cGeometryInfo;

    struct tEnvData
    {
        hkVector4 m_ModelOffset;          // 0x0
        hkMoppCode *pMoppCode;            // 0x10
        cGeometryInfo *pGeomData;         // 0x14
        cCustomMaterial *m_pMaterialData; // 0x18, one for each subpart
        hkMoppBvTreeShape *m_pMoppShape;  // 0x1C

        CD2_LAYOUT_CHECKS(tEnvData,
            CD2_OFFSET(tEnvData, m_pMaterialData, 0x18))
    };
}

#endif // PHYSICS_TENVDATA_H
