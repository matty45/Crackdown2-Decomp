// Damage::cDamage: STAND-IN. RuffKing's and Burn's class (Damage/cDamage.h), whose layout CD2 shares: cGameBase's
// TakeDamage (0x826512C0) reads the amount at +0x54, cProp's and cEquipment's damage effects (0x8272B2B0, 0x8272B540,
// 0x82605710) pass the location at +0x10 and the direction at +0x20 times the force at +0x50 to ApplyPointImpulse and
// test the attacker's safe pointer (+0x68), the impact type (+0x8C) and the subtype (+0x90), and
// cGameModeManager::OnPlayerDied (0x828409D0) reads the instigator's (+0x58). The bit-fields at +0x9C are not declared.
#ifndef DAMAGE_CDAMAGE_H
#define DAMAGE_CDAMAGE_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/vec3.h"
#include "gom/game_base.h"
#include "CHARACTER/cCharacterInterface.h"
#include "Damage/damage_types.h"
#include "PHYSICS/cCustomMaterial.h"

namespace Damage
{
    class cDamage : public Fun_Runtime::cRegisteredClass
    {
    public:
        // Inline in Burn; CD2 expands them.
        float RetAmount() const { return m_fDamage; }
        const Fun_Runtime::Vec3 &RetLocation() const { return m_HitLocation; }
        const Fun_Runtime::Vec3 &RetDirection() const { return m_HitDirection; }
        const Fun_Runtime::Vec3 &RetHitNormal() const { return m_HitNormal; }
        float RetForceLength() const { return m_fForceLength; }
        Fun_Runtime::Vec3 RetForce() const { return m_HitDirection * m_fForceLength; }
        eDamageType RetDamageType() const { return m_DamageType; }
        eDamageImpactType RetDamageImpactType() const { return m_eDamageImpactType; }
        eDamageSubType RetDamageSubType() const { return m_eDamageSubType; }
        eDamageActivator RetDamageActivationType() const { return m_eDamageActivator; }
        const Fun_Runtime::Vec3 &RetInstigatorPosition() const { return m_InstigatorPosition; }
        // Out of line in RuffKing (0x82489E78); CD2 expands it.
        cGameBase *RetInstigator() const { return m_pInstigator; }
        CHARACTER::cCharacterInterface *RetAttacker() const { return m_pAttacker; }

    protected:
        PHYSICS::cCustomMaterial m_Material;                                            // 0x4
        Fun_Runtime::Vec3 m_HitLocation;                                                // 0x10
        Fun_Runtime::Vec3 m_HitDirection;                                               // 0x20
        Fun_Runtime::Vec3 m_HitNormal;                                                  // 0x30
        Fun_Runtime::Vec3 m_InstigatorPosition;                                         // 0x40
        float m_fForceLength;                                                           // 0x50
        float m_fDamage;                                                                // 0x54
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pInstigator;                    // 0x58
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacterInterface> m_pAttacker; // 0x68
        unsigned int m_nEquipmentPrototypeID;                                           // 0x78
        int m_nPointOfInterest;                                                         // 0x7C
        unsigned short m_nDamageID;                                                     // 0x80
        int m_eHitLocation;                                                             // 0x84, CHARACTER::etBones there
        char m_eTargetSubTarget;                                                        // 0x88
        eDamageImpactType m_eDamageImpactType;                                          // 0x8C
        eDamageSubType m_eDamageSubType;                                                // 0x90
        eDamageType m_DamageType;                                                       // 0x94
        eDamageActivator m_eDamageActivator;                                            // 0x98
        unsigned char m_nFlags;                                                         // 0x9C

        CD2_LAYOUT_CHECKS(cDamage,
            CD2_SIZE(cDamage, 0xA0)
            CD2_OFFSET(cDamage, m_HitLocation, 0x10)
            CD2_OFFSET(cDamage, m_fForceLength, 0x50)
            CD2_OFFSET(cDamage, m_pInstigator, 0x58)
            CD2_OFFSET(cDamage, m_pAttacker, 0x68)
            CD2_OFFSET(cDamage, m_eDamageSubType, 0x90)
            CD2_OFFSET(cDamage, m_nFlags, 0x9C))
    };
}

#endif
