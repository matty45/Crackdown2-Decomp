// STAND-IN: descriptive prototype name is ours; CD2's MakeNew (0x826354F0) allocates 0x4B0 and calls its constructor
// (0x82639B18), which calls cCWWeaponPrototype's (0x82608930) and installs table 0x8212A1A8. Own fields are not
// recovered. Slot 5 names the inherited CAttributeHandler::Init interface (0x82635570).
#ifndef CD2_UNKNOWN_CSUCKNBLOWGUNPROTOTYPE_H
#define CD2_UNKNOWN_CSUCKNBLOWGUNPROTOTYPE_H
#include "Equip/cCWWeapon.h"
#include "fun_runtime/vec3.h"
namespace unknown
{
    class cSucknBlowGunPrototype : public Equip::cCWWeapon::cCWWeaponPrototype
    {
    public:
        cSucknBlowGunPrototype(const RWS::CAttributePacket &);
        virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

    protected:
        friend class cSucknBlowGun;
        // CD2 0x82638810 reads the float at +0x490; the name is ours.
        unsigned char m_unmodelled3E0[0x460 - 0x3E0];
        // CD2's constructor stores a zero vector here (a vector store from ZeroVec) and 0x82638FD8 passes
        // its address to the matrix translation helper; the name is ours.
        Fun_Runtime::Vec3 m_vRawOffset;   // 0x460
        // CD2 0x82638288 passes this float to cParticleEffectInstance::FadeOut. Name ours.
        float m_fUnknown470;   // 0x470
        unsigned char m_unmodelled474[0x48C - 0x474];
        // CD2 0x826369B0 compares a body's mass (float) against this. Name ours.
        float m_fTargetMassThreshold;   // 0x48C
        float m_fAttackRange;   // 0x490
        unsigned char m_unmodelled494[0x4B0 - 0x494];

        CD2_LAYOUT_CHECKS(cSucknBlowGunPrototype,
            CD2_SIZE(cSucknBlowGunPrototype, 0x4B0)
            CD2_OFFSET(cSucknBlowGunPrototype, m_vRawOffset, 0x460)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fUnknown470, 0x470)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fTargetMassThreshold, 0x48C)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fAttackRange, 0x490))
    };
}
#endif
