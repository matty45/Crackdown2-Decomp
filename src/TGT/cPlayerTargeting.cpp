// src/TGT/cPlayerTargeting.cpp
//
// RuffKing and Burn cPlayerTargeting.obj (Libraries/Shared/Targeting/cPlayerTargeting.cpp). Only the function that the
// suck'n'blow gun needs in its link is here; the ranges and their evidence are in config/splits.txt.

#include "CHARACTER/cCharacter.h"
#include "PHYSICS/cRaycast.h"
#include "PLAYER/cPlayer.h"
#include "Prop/cTurretBase.h"
#include "RPG/cRPGGlobals.h"
#include "TGT/cPlayerTargeting.h"
#include "unknown/cVirtualCamera.h"

namespace TGT
{
    // CD2 0x827796B8. The ray starts beside the owner, not at the camera, so that nothing between the two is hit.
    bool cPlayerTargeting::DoTargetingTrace(Fun_Runtime::Vec3 *pHitPosition, cGameBase **pHitTarget, PHYSICS::cBody *pIgnoreBody)
    {
        PLAYER::cPlayer *pPlayer = m_pOwner->RetPlayer();
        if (!pPlayer)
            return false;
        unknown::cVirtualCamera *pCamera = pPlayer->RetVirtualCamera();
        if (!pCamera)
            return false;

        Fun_Runtime::Mtx mCamera = pCamera->RetTransform();
        Fun_Runtime::Vec3 vTarget = mCamera.RowPos() + (mCamera.RowRight() * G_ReticuleOffset.x
            + mCamera.RowUp() * G_ReticuleOffset.y + mCamera.RowAt() * G_ReticuleOffset.z);
        Fun_Runtime::Vec3 vStart = pCamera->CalcCameraPoint();
        Fun_Runtime::Vec3 vDirection = vTarget - vStart;
        vDirection.Normalize();

        float fRange = RPG::G_RPGGlobals.m_fRegularTargetingDistance;
        float fToOwner = Fun_Runtime::Length(vStart - m_pOwner->RetScriptPosition());
        vStart += vDirection * fToOwner;

        if (m_pOwner->RetActionManager().IsAimingTurret())
        {
            Prop::cTurretBase *pTurret = (m_pOwner->RetActionManager().RetInteractionProp()
                && m_pOwner->RetActionManager().RetInteractionProp()->IsA(*Prop::cTurretBase::ms_pcTurretBaseClass))
                ? static_cast<Prop::cTurretBase *>(m_pOwner->RetActionManager().RetInteractionProp()) : 0;
            if (pTurret)
            {
                Fun_Runtime::Vec3 vAttackDir;
                pTurret->GetAttackOriginAndDir(0, &vAttackDir);
                vAttackDir.y = 0.0f;
                float fLength = Fun_Runtime::Length(Fun_Runtime::Vec3(vDirection.x, 0.0f, vDirection.z));
                vAttackDir.Normalize();
                vAttackDir *= fLength;
                vAttackDir.y = vDirection.y;
                vDirection = vAttackDir;
                vDirection.Normalize();
            }
        }

        if (fRange < fToOwner)
            fRange = fToOwner;
        Fun_Runtime::Vec3 vEnd = vStart + vDirection * fRange;

        PHYSICS::tRayCastResult result;
        const hkCollidable *pIgnoreCollidable = 0;
        if (pIgnoreBody)
        {
            if (m_pOwner->HasCollidable())
                pIgnoreCollidable = m_pOwner->RetPtrCollidable();
        }
        else
            pIgnoreBody = m_pOwner;

        bool bHit = PHYSICS::cRayCast::CastRayFilterInfo(vStart, vEnd, 0x2178DBD7, &result, pIgnoreCollidable,
            pIgnoreBody, 0);
        if (pHitPosition)
            *pHitPosition = vStart + (vEnd - vStart) * result.fMinDist;
        if (pHitTarget)
            *pHitTarget = result.pBody;
        return bHit;
    }
}
