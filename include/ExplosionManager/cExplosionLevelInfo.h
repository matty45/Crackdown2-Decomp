// STAND-IN: reference refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/ExplosionManager/cExplosionLevelInfo.h.
// CD2's registrar at 0x82FD5440 gives size 0x80. The deleting destructor at
// 0x8263E6E0 resets this class's vptr and calls CAttributeHandler's destructor.
// Attribute offsets agree with the reference and CD2's factory at 0x8263E5E0.
#ifndef EXPLOSIONMANAGER_CEXPLOSIONLEVELINFO_H
#define EXPLOSIONMANAGER_CEXPLOSIONLEVELINFO_H

#include "rws/attributes.h"
#include "cd2/layout.h"
#include "fun_runtime/vec3.h"
#include <vector>

class cGameBase;
namespace CHARACTER { class cCharacter; }
namespace PHYSICS { class cDynamicBody; }
namespace GangManager { class cFactionInfo; }

namespace ExplosionManager
{
    class cExplosionLevelInfo : public RWS::CAttributeHandler
    {
        unsigned int m_nLevel;
        float m_fExplosionTime, m_fVFXScale, m_fFreakDeathVFXScale, m_fAcidVFXScale;
        float m_fAccumulationRadius, m_fMaxDamage, m_fMinDamage, m_fMaxForce;
        float m_fDamageRadius, m_fDecalRadius;
        int m_nExplosionEffectLevel;
        Fun_Runtime::Vec3 m_vDirectionOffset;
        float m_fExplosionSoundVolume;
        int m_nWaterExplosionVFXID, m_nUVExplosionVFXID, m_nAcidExplosionVFXID, m_nFreakDeathExplosionVFXID;
        float m_fCameraShakeAmount;

    public:
        // RuffKing's name; CD2 0x8383A498. The queries collect the bodies in the clear radius here.
        static std::vector<PHYSICS::cDynamicBody *> ms_vBodies;
        // CD2 factory 0x8263E5E0 contains the full initialization sequence.
        __forceinline cExplosionLevelInfo(const RWS::CAttributePacket &);
        virtual ~cExplosionLevelInfo() {}
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual bool HandleDataInNewDesignBuild();

        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's accessor; CD2's cExplosiveGrenade::RetDamageRadius (0x8261DAD0) reads +0x3C.
        float RetDamageRadius() const { return m_fDamageRadius; }
        // RuffKing's names and signatures; CD2 0x8263E740, 0x8263E7D0 and 0x8263E928 follow this class's code and read
        // m_fDamageRadius.
        float RetClearRadius(CHARACTER::cCharacter *pOwner, cGameBase *pTarget) const;
        bool IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        bool IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        // CD2 0x8263E998, called by cProp's and cVehicle's slot 281 (0x8221A208, 0x826DA678); no reference build has it. It
        // looks for a living character whose faction the given one counts as a friend. Name ours.
        bool IsAreaClearOfFriends(const Fun_Runtime::Vec3 &vecPos, const GangManager::cFactionInfo *pFaction) const;

        CD2_LAYOUT_CHECKS(cExplosionLevelInfo,
            CD2_SIZE(cExplosionLevelInfo, 0x80)
            CD2_OFFSET(cExplosionLevelInfo, m_nLevel, 0x18)
            CD2_OFFSET(cExplosionLevelInfo, m_fDamageRadius, 0x3C)
            CD2_OFFSET(cExplosionLevelInfo, m_vDirectionOffset, 0x50)
            CD2_OFFSET(cExplosionLevelInfo, m_fExplosionSoundVolume, 0x60)
            CD2_OFFSET(cExplosionLevelInfo, m_fCameraShakeAmount, 0x74))
    };
}

#endif
