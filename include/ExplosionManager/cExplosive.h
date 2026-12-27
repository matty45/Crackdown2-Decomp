// ExplosionManager::cExplosive (Crackdown 2): STAND-IN; names, types and order from RuffKing's
// ExplosionManager/cExplosive.h, modelled up to the explosion level. CD2's grenades and projectiles store their level
// at +0xD4 of the explosive they own (cExplosiveGrenade::SetExplosiveLevel 0x8261D690, cHWProjectile's
// SetExplosiveSkillLevel 0x8262B250), RuffKing's m_nLevel offset; the fields after it are not checked against CD2 yet.
#ifndef EXPLOSIONMANAGER_CEXPLOSIVE_H
#define EXPLOSIONMANAGER_CEXPLOSIVE_H

#include "cd2/layout.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/safedeletablepointer.h"
#include "ExplosionManager/cExplosionManager.h"
#include "ExplosionManager/cExplosionLevelInfo.h"
#include "ExplosionManager/eDetonationType.h"

class cGameBase;
namespace PHYSICS { class cBody; }
namespace CHARACTER { class cCharacterInterface; class cCharacter; }

namespace ExplosionManager
{
    class cExplosionCallback;

    class cExplosive
    {
    public:
        // CD2 0x823B86E0; cExplosionManager::GetExplosive calls it on a slot of the pool.
        cExplosive();
        virtual ~cExplosive();
        // RuffKing's signature; CD2's cProp::SetExplosive (0x8272BE98) calls it at 0x8263F770.
        bool Init(PHYSICS::cBody *pAttach, unsigned int nLevel, bool bLive,
            cExplosionCallback *pCallback, bool bDeleteOnDetonation);
        // RuffKing's (out of line there); CD2 expands it into its callers.
        void SetLevel(unsigned int nLevel) { m_nLevel = nLevel; }
        // RuffKing's (out of line there); CD2 expands both in cHWProjectile's (0x8262D380, 0x8262D400).
        bool IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
            const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
        {
            if (cExplosionManager::RetExplosionManager())
            {
                cExplosionLevelInfo *pInfo = cExplosionManager::RetExplosionManager()->RetLevelInfo(m_nLevel);
                if (pInfo)
                    return pInfo->IsTargetTooClose(pOwner, pTarget, vecPos, vecTargetFocusPoint);
            }
            return true;
        }
        bool IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget,
            const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
        {
            if (cExplosionManager::RetExplosionManager())
            {
                cExplosionLevelInfo *pInfo = cExplosionManager::RetExplosionManager()->RetLevelInfo(m_nLevel);
                if (pInfo)
                    return pInfo->IsTargetAreaClear(pOwner, pTarget, vecTargetFocusPoint);
            }
            return true;
        }
        unsigned int RetLevel() const { return m_nLevel; }
        // RuffKing's out-of-line IsLive, inlined by CD2's cProp::CanExplode (0x8272BF48): the live byte at +0xE7 and
        // the attach payload's null-checked cBody conversion (payload at +0xAC, cBody at -0x1C).
        bool IsLive() const { return m_bLive && m_pAttachObject != 0; }
        // RuffKing's (out of line there); CD2 expands it into cProp::Detonate (0x8272D2C0).
        void SetLive(bool bLive) { m_bLive = bLive; }
        // RuffKing's; CD2 0x8263F918, which has no bApplyDecal before the last parameter. The defaults are ours:
        // cProp::Detonate passes these values.
        void Detonate(cGameBase *pInstigator, CHARACTER::cCharacterInterface *pAttacker, unsigned char nActivationType,
            bool bVisible, bool bInstant, eDetonationType eDT, const Fun_Runtime::Mtx &mTransform,
            const Fun_Runtime::Mtx &mLocalOffset = Fun_Runtime::IdentityMtx, unsigned short nMaterialID = 0,
            const Fun_Runtime::OldVec3 &vDecalPosition = Fun_Runtime::ZeroVec);

    private:
        Fun_Runtime::Mtx m_mtxTransform;                                            // 0x10
        Fun_Runtime::Mtx m_mtxLocalOffset;                                          // 0x50
        Fun_Runtime::Vec3 m_vDecalPosition;                                         // 0x90
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_pAttachObject;         // 0xA0
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pInstigator;                // 0xB0
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacterInterface> m_pAttacker; // 0xC0
        cExplosionCallback *m_pCallback;                                            // 0xD0
        unsigned int m_nLevel;                                                      // 0xD4
        // RuffKing's tail; CD2's cProp::CanExplode (0x8272BF48) reads m_bLive at +0xE7.
        unsigned int m_nDetonationTime_msec;                                        // 0xD8
        unsigned int m_nEquipmentID;                                                // 0xDC
        int m_eDetType;                                                             // 0xE0
        unsigned short m_nMaterialID;                                               // 0xE4
        bool m_bDeleteOnDetonation;                                                 // 0xE6
        bool m_bLive;                                                               // 0xE7
        bool m_bVisible;                                                            // 0xE8
        bool m_bApplyDecal;                                                         // 0xE9
        unsigned char m_nActivationType;                                            // 0xEA
        bool m_bDebugFlag;                                                          // 0xEB
        unsigned int m_ChainLength;                                                 // 0xEC

        CD2_LAYOUT_CHECKS(cExplosive,
            CD2_OFFSET(cExplosive, m_pCallback, 0xD0)
            CD2_OFFSET(cExplosive, m_nLevel, 0xD4)
            CD2_OFFSET(cExplosive, m_bLive, 0xE7))
    };

    // CD2 0x823B8418: RuffKing's cExplosive::IsInDangerZone, out of line in an unscaffolded object. Address name ours.
    bool Ext_823B8418(const cExplosive *pExplosive, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetPos);
}

#endif // EXPLOSIONMANAGER_CEXPLOSIVE_H
