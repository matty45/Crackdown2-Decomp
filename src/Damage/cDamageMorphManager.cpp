// src/Damage/cDamageMorphManager.cpp
//
// Damage::cDamageMorphManager (RuffKing's Damage/cDamageMorphManager.cpp). CD2's object runs at least from the deleting
// destructor (0x825FC0E0) to ForceDamagedFraction (0x825FC7F8), both in the class's table 0x8211EB08; config/splits.txt
// has the range. Its other functions are open (py -I tools/cd2.py tasks src/Damage/cDamageMorphManager.cpp).
//
// cVehicle's destructor (0x826CE0E8) keeps a value in r5 across ClearMorphSections, which never writes r5: under LTCG
// it needs this body.

#include "Damage/cDamageMorphManager.h"
#include "Damage/cComponent.h"
#include "Damage/cMorphSection.h"
#include "PHYSICS/cDynamicBody.h"
#include "PHYSICS/cObjectModel.h"
#include "PHYSICS/tDamageBox.h"
#include "fun_runtime/mtx.h"

namespace Damage
{
    // CD2 0x825FC378: the material of the closest section the hit position touches.
    bool cDamageMorphManager::CalcHitMaterial(Fun_Runtime::Vec3 &HitPos, PHYSICS::cCustomMaterial *pMaterial)
    {
        bool bHit = false;
        cMorphSection *pClosest = NULL;
        if (m_pParent->HasNGBFlags(1))
        {
            float fClosestDist = 10000.0f;
            cMorphSection **end = &m_apMorphSections[m_nNumMorphSections];
            for (cMorphSection **it = m_apMorphSections; it != end; ++it)
            {
                float fDist = 100.0f;
                cMorphSection *pSection = *it;
                if (pSection->IsValidHitLocation(HitPos, m_pParent->RetTransform(), &fDist) && fDist < fClosestDist)
                {
                    fClosestDist = fDist;
                    bHit = true;
                    pClosest = pSection;
                    *pMaterial = pSection->m_pComponent->m_pCollision->RetMaterialData();
                }
            }
            if (pClosest && pClosest->m_nDamage >= 255 && pMaterial->m_PhysicsCollisionRef == 14)
            {
                pMaterial->m_PhysicsCollisionRef = 28;
                pMaterial->m_AudioCollisionRef = 0;
            }
        }
        return bHit;
    }

    // CD2 0x825FC728: return every section to the pool.
    void cDamageMorphManager::ClearMorphSections()
    {
        cMorphSection **end = &m_apMorphSections[m_nNumMorphSections];
        for (cMorphSection **it = m_apMorphSections; it != end; ++it)
            ms_MorphSectionPool.ReturnOne(*it);
        m_nNumMorphSections = 0;
    }

    // CD2 0x825FC870: whether the sphere touches the box; *pRetDist is the distance from its centre to the box's.
    // RuffKing's name and parameters. Its one caller passes 0.2f, which LTCG folds into the body (0.2f and its square).
    static bool SphereAABBCheck(const Fun_Runtime::Vec3 &vecSphereCentre, float fSphereRadius,
                                const PHYSICS::tDamageBox *InBox, float *pRetDist)
    {
        *pRetDist = Length(vecSphereCentre - (InBox->Max + InBox->Min) * 0.5f);
        bool bInside = *pRetDist <= fSphereRadius;
        if (bInside)
            return bInside;

        float fDistSq = 0.0f;
        if (vecSphereCentre.x < InBox->Min.x)
        {
            const float fDelta = vecSphereCentre.x - InBox->Min.x;
            fDistSq += fDelta * fDelta;
        }
        else if (vecSphereCentre.x > InBox->Max.x)
        {
            const float fDelta = vecSphereCentre.x - InBox->Max.x;
            fDistSq += fDelta * fDelta;
        }
        if (vecSphereCentre.y < InBox->Min.y)
        {
            const float fDelta = vecSphereCentre.y - InBox->Min.y;
            fDistSq += fDelta * fDelta;
        }
        else if (vecSphereCentre.y > InBox->Max.y)
        {
            const float fDelta = vecSphereCentre.y - InBox->Max.y;
            fDistSq += fDelta * fDelta;
        }
        if (vecSphereCentre.z < InBox->Min.z)
        {
            const float fDelta = vecSphereCentre.z - InBox->Min.z;
            fDistSq += fDelta * fDelta;
        }
        else if (vecSphereCentre.z > InBox->Max.z)
        {
            const float fDelta = vecSphereCentre.z - InBox->Max.z;
            fDistSq += fDelta * fDelta;
        }
        return fDistSq <= fSphereRadius * fSphereRadius;
    }

    // CD2 0x825FC970.
    bool cMorphSection::IsValidHitLocation(const Fun_Runtime::Vec3 &vecHitLocation, const Fun_Runtime::Mtx &matXForm,
                                           float *pRetDist)
    {
        bool bHit = false;
        const PHYSICS::tDamageBox *pBox = m_pComponent->m_pCollision->RetDamageBox(m_nIndex);
        if (pBox && m_pComponent->m_pCollision->RetFrameReference() != -1)
        {
            Fun_Runtime::Mtx matInverse(matXForm);
            Fun_Runtime::Invert(matInverse);
            const Fun_Runtime::Vec3 vPoint(vecHitLocation.x, vecHitLocation.y, vecHitLocation.z);
            const Fun_Runtime::Vec3 vLocal(Fun_Runtime::TransPoint(vPoint, matInverse));
            bHit = SphereAABBCheck(Fun_Runtime::Vec3(vLocal.x, vLocal.y, vLocal.z), 0.2f, pBox, pRetDist);
        }
        return bHit;
    }
}
