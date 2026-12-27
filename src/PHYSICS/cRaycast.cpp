// src/PHYSICS/cRaycast.cpp
//
// RuffKing and Burn cRaycast.obj (Libraries/Shared/Physics/cRaycast.cpp): PHYSICS::cRayCast's static ray casts. Only the
// functions that the suck'n'blow gun needs in its link are here; the ranges and their evidence are in config/splits.txt.

#include "Havok/hkMonitorStream.h"
#include "Havok/hkShape.h"
#include "Havok/hkWorldObject.h"
#include "Havok/hkWorldRayCastInput.h"
#include "Havok/hkWorldRayCastOutput.h"
#include "PHYSICS/PhysicsConversions.h"
#include "PHYSICS/cBody.h"
#include "PHYSICS/cCustomGroupFilter.h"
#include "PHYSICS/cCustomMaterial.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"
#include "PHYSICS/cRaycast.h"
#include "PHYSICS/cShapeHelper.h"

namespace PHYSICS
{
    // CD2 0x82274678. A world object's property 0 is the body it belongs to; one with property 3 has none.
    bool cRayCast::FillInResults(hkShapeRayCastOutput &output, const hkCollidable *pCollidable, tRayCastResult *pRayResult,
        cCustomMaterial *pMaterialInfo)
    {
        HK_TIMER_BEGIN("cRayCast::FillInResults", 0);

        hkVector4ToVec3(output.m_normal, pRayResult->HitNormal);
        pRayResult->fMinDist = output.m_hitFraction;
        pRayResult->pBody = 0;

        int nType = pCollidable->getType();
        if (pCollidable->getShape()->getType() == HK_SHAPE_MOPP)
        {
            hkWorldObject *pObject = hkGetWorldObject(pCollidable);
            if (pObject->hasProperty(0))
                pRayResult->pBody = static_cast<cBody *>(pObject->getProperty(0).getPtr());
            if (pMaterialInfo && pRayResult->pBody)
                *pMaterialInfo = cShapeHelper::RetCustomMaterial_MOPP(pRayResult->pBody->RetCollisionData(), pCollidable,
                    output.m_shapeKey);
        }
        else if (nType == hkWorldObject::BROAD_PHASE_ENTITY)
        {
            hkWorldObject *pObject = hkGetWorldObject(pCollidable);
            if (pObject->hasProperty(3))
                pRayResult->pBody = 0;
            if (pObject->hasProperty(0))
                pRayResult->pBody = static_cast<cBody *>(pObject->getProperty(0).getPtr());
            if (pMaterialInfo)
            {
                if (!pRayResult->pBody)
                    *pMaterialInfo = DEFAULT_MATERIAL;
                else
                    *pMaterialInfo = pRayResult->pBody->RetCustomMaterial(pCollidable, output.m_shapeKey);
            }
        }
        else if (nType == hkWorldObject::BROAD_PHASE_PHANTOM)
        {
            hkWorldObject *pObject = hkGetWorldObject(pCollidable);
            if (pObject->hasProperty(0))
            {
                pRayResult->pBody = static_cast<cBody *>(pObject->getProperty(0).getPtr());
                if (pMaterialInfo)
                    *pMaterialInfo = TORSO_MATERIAL;
            }
        }

        HK_TIMER_END();
        return pRayResult->pBody != 0;
    }

    // CD2 0x822EE790. Without a place for the result, only whether something was hit is found out.
    bool cRayCast::CastRayFilterInfo(const Fun_Runtime::Vec3 &Start, const Fun_Runtime::Vec3 &End, unsigned int nFilterInfo,
        tRayCastResult *pRayResult, const hkCollidable *ignoreCollidable, const cBody *ignoreBody, cCustomMaterial *pMaterialInfo)
    {
        hkWorldRayCastInput input;
        Vec3TohkVector4(Start, input.m_from);
        Vec3TohkVector4(End, input.m_to);
        if (nFilterInfo)
        {
            input.m_enableShapeCollectionFilter = true;
            input.m_filterInfo = nFilterInfo;
        }
        else
            input.m_enableShapeCollectionFilter = false;

        hkWorldRayCastOutput output;
        if (pRayResult)
        {
            CastThatRay(ignoreCollidable, ignoreBody, input, output);
            if (!output.hasHit())
            {
                pRayResult->fMinDist = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1;
                pRayResult->pBody = 0;
                return false;
            }
            return FillInResults(output, output.m_rootCollidable, pRayResult, pMaterialInfo);
        }
        return CastThatRayBoolian(ignoreCollidable, ignoreBody, input);
    }

    bool cRayCast::CastRayObject(const Fun_Runtime::Vec3 &Start, const Fun_Runtime::Vec3 &End, tRayCastResult *pRayResult,
        const hkCollidable *TestCollidable, const cBody *TestBody)
    {
        HK_TIMER_BEGIN("cRayCast::CastRayObject", 0);

        hkWorldRayCastInput input;
        hkWorldRayCastOutput output;
        Vec3TohkVector4(Start, input.m_from);
        Vec3TohkVector4(End, input.m_to);
        input.m_enableShapeCollectionFilter = true;
        input.m_filterInfo = 0xFFFFFFFF;

        cCustomGroupFilter *pFilter = cPhysicsUniverse::RetGroupFilter();
        pFilter->SetMatchCollidable(const_cast<hkCollidable *>(TestCollidable));
        pFilter->SetMatchBody(const_cast<cBody *>(TestBody));
        pFilter->SetObjectMatchMode(true);
        cPhysicsUniverse::m_pPrimaryWorld->castRay(input, output);
        pFilter->SetObjectMatchMode(false);

        if (!output.hasHit())
        {
            if (pRayResult)
            {
                pRayResult->fMinDist = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1;
                pRayResult->pBody = 0;
            }
            HK_TIMER_END();
            return false;
        }

        if (pRayResult)
        {
            HK_TIMER_END();
            return FillInResults(output, output.m_rootCollidable, pRayResult, 0);
        }

        HK_TIMER_END();
        return true;
    }
}
