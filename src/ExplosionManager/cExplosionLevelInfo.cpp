// ExplosionManager/cExplosionLevelInfo.cpp.
// Reference layout: refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/ExplosionManager/cExplosionLevelInfo.h.
// CD2 inlines the constructor in its factory; it supplies the vtable used by the deleting destructor.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "ExplosionManager/cExplosionLevelInfo.h"
#include "cd2/memory.h"
#include "rws/classfactory.h"
#include "fun_runtime/class.h"
#include "CHARACTER/cCharacterInterface.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "Kaim/CTimeManager.h"
#include "AI/EstimatedTaskTimes.h"

namespace ExplosionManager
{
    cExplosionLevelInfo::cExplosionLevelInfo(const RWS::CAttributePacket &)
        : m_nLevel(0), m_fExplosionTime(1.0f), m_fVFXScale(1.0f),
          m_fAccumulationRadius(5.0f),
          m_fMaxDamage(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_fMinDamage(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_fMaxForce(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_fDamageRadius(10.0f), m_fDecalRadius(5.0f),
          m_nExplosionEffectLevel(Fun_Runtime::g_GlobalConstants.CONST_INT_0),
          m_fExplosionSoundVolume(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_nWaterExplosionVFXID(-1), m_nUVExplosionVFXID(-1), m_fCameraShakeAmount(20.0f)
    {
    }

    RWS::CAttributeHandler *cExplosionLevelInfo::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cExplosionLevelInfo(packet);
    }

    const char *cExplosionLevelInfo::RetClassName() const
    {
        return "cExplosionLevelInfo";
    }

    float cExplosionLevelInfo::RetClearRadius(CHARACTER::cCharacter *pOwner, cGameBase *pTarget) const
    {
        float fRadius = m_fDamageRadius;
        if (pOwner)
            fRadius += pOwner->RetRadius();
        if (pTarget)
            fRadius += pTarget->RetRadius();
        return fRadius * 1.25f;
    }

    bool cExplosionLevelInfo::IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        bool bClear = true;
        float fRadius = RetClearRadius(pOwner, pTarget);
        Fun_Runtime::Vec3 vHalfExtents;
        vHalfExtents.Set(fRadius, fRadius, fRadius);
        if (PHYSICS::cPhysicsUniverse::FindBodiesInAabb(vecTargetFocusPoint, vHalfExtents, ms_vBodies))
        {
            std::vector<PHYSICS::cDynamicBody *>::iterator end = ms_vBodies.end();
            for (std::vector<PHYSICS::cDynamicBody *>::iterator it = ms_vBodies.begin(); it != end; ++it)
            {
                if (*it && (*it)->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
                {
                    CHARACTER::cCharacter *pCharacter = static_cast<CHARACTER::cCharacter *>(*it);
                    if (pCharacter && pCharacter != pTarget && pCharacter != pOwner && pCharacter->IsAlive() &&
                        pCharacter->RetController() && pOwner->IsFriend(pCharacter->RetController()))
                    {
                        bClear = false;
                        break;
                    }
                }
            }
        }
        Kaim::CTimeManager::GetInstance().RunEstimatedTaskCallBack(AI::g_fEstimatedTaskTimes[7]);
        return bClear;
    }

    bool cExplosionLevelInfo::IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        float fRadius = RetClearRadius(pOwner, pTarget);
        return Fun_Runtime::LengthSq(vecTargetFocusPoint - vecPos) <= fRadius * fRadius;
    }

    bool cExplosionLevelInfo::IsAreaClearOfFriends(const Fun_Runtime::Vec3 &vecPos, const GangManager::cFactionInfo *pFaction) const
    {
        bool bClear = true;
        float fRadius = (m_fDamageRadius + 0.4f) * 1.25f;
        Fun_Runtime::Vec3 vHalfExtents;
        vHalfExtents.Set(fRadius, fRadius, fRadius);
        if (PHYSICS::cPhysicsUniverse::FindBodiesInAabb(vecPos, vHalfExtents, ms_vBodies))
        {
            std::vector<PHYSICS::cDynamicBody *>::iterator end = ms_vBodies.end();
            for (std::vector<PHYSICS::cDynamicBody *>::iterator it = ms_vBodies.begin(); it != end; ++it)
            {
                if (*it && (*it)->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
                {
                    CHARACTER::cCharacter *pCharacter = static_cast<CHARACTER::cCharacter *>(*it);
                    if (pCharacter && pCharacter->IsAlive() && pCharacter->RetController() &&
                        pFaction->m_anGangRelationship[pCharacter->RetController()->RetGangIndex()] == GangManager::eFriend)
                    {
                        bClear = false;
                        break;
                    }
                }
            }
        }
        Kaim::CTimeManager::GetInstance().RunEstimatedTaskCallBack(AI::g_fEstimatedTaskTimes[7]);
        return bClear;
    }

    static RWS::CClassFactory::CRegistrar cExplosionLevelInfoRegistrar(
        "cExplosionLevelInfo", cExplosionLevelInfo::MakeNew, 0x80, false);
}
