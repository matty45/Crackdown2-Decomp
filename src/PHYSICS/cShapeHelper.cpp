// src/PHYSICS/cShapeHelper.cpp
//
// RuffKing and Burn cShapeHelper.obj (Libraries/Shared/Physics/cShapeHelper.cpp). Only the functions that the ray casts need in
// their link are here; the range and its evidence are in config/splits.txt.

#include "Havok/hkCollidable.h"
#include "Havok/hkMeshShape.h"
#include "Havok/hkMoppBvTreeShape.h"
#include "PHYSICS/cColData.h"
#include "PHYSICS/cCustomMaterial.h"
#include "PHYSICS/cShapeHelper.h"
#include "PHYSICS/tEnvData.h"

namespace PHYSICS
{
    int cShapeHelper::GetMoppSubPartNumber(const hkCollidable *pCollidable, unsigned int Key)
    {
        if (pCollidable->getShape()->getType() == HK_SHAPE_MOPP)
        {
            const hkMoppBvTreeShape *moppShape = static_cast<const hkMoppBvTreeShape *>(pCollidable->getShape());
            if (moppShape->getShapeCollection()->getType() == HK_SHAPE_TRIANGLE_COLLECTION)
            {
                const hkMeshShape *meshShape = static_cast<const hkMeshShape *>(moppShape->getShapeCollection());
                return Key >> (32 - meshShape->getNumBitsForSubpartIndex());
            }
        }
        return 0;
    }

    const cCustomMaterial &cShapeHelper::RetCustomMaterial_MOPP(cColData *pColData, const hkCollidable *Collidable,
        unsigned int Key)
    {
        int nMoppSubpart = GetMoppSubPartNumber(Collidable, Key);
        return pColData->RetEnvPtr()->m_pMaterialData[nMoppSubpart];
    }
}
