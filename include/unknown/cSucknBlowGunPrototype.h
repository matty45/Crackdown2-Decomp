// STAND-IN: descriptive prototype name is ours; CD2's MakeNew (0x826354F0) allocates 0x4B0 and calls its constructor
// (0x82639B18), which calls cCWWeaponPrototype's (0x82608930) and installs table 0x8212A1A8. Own fields are not
// recovered. Slot 5 names the inherited CAttributeHandler::Init interface (0x82635570).
#ifndef CD2_UNKNOWN_CSUCKNBLOWGUNPROTOTYPE_H
#define CD2_UNKNOWN_CSUCKNBLOWGUNPROTOTYPE_H
#include "Equip/cCWWeapon.h"
#include "Equip/tPulseProfile.h"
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
        // CD2's constructor and attributes fill cPulseRiflePrototype's profile here; StartPulse passes its address on.
        Equip::tPulseProfile m_PulseProfile;   // 0x3E0
        // CD2's HandleAttributes (0x82639D30) fills these four with cParticleEffectManager::RetEffectId; the update functions
        // spawn the first at the target (0x82638A00), the second at the muzzle or the target (0x82638EA0, 0x82639180)
        // and the last at the muzzle while a body is held (0x82639020). Names ours.
        int m_nTargetEffectID;    // 0x420
        int m_nPulseEffectID;     // 0x424
        int m_nUnknown428;        // 0x428
        int m_nHoldEffectID;      // 0x42C
        // The scales of those effects' matrices, one per axis; (1, 1, 1) unless the attributes set them. Names ours.
        Fun_Runtime::Vec3 m_vTargetPulseScale; // 0x430
        Fun_Runtime::Vec3 m_vMuzzlePulseScale; // 0x440
        Fun_Runtime::Vec3 m_vHoldEffectScale;  // 0x450
        // CD2's constructor stores a zero vector here (a vector store from ZeroVec) and 0x82638FD8 passes
        // its address to the matrix translation helper; the name is ours.
        Fun_Runtime::Vec3 m_vRawOffset;   // 0x460
        // CD2 0x82638288 passes this float to cParticleEffectInstance::FadeOut. Name ours.
        float m_fUnknown470;   // 0x470
        // 0x82638A00: starts the target effect half way to the target, and its width. Names ours.
        bool m_bCentreTargetEffect; // 0x474
        float m_fTargetEffectWidth; // 0x478
        // How far ahead of the character the gun looks for bodies (0x82638640, 0x82639738). Names ours; an accessor, because
        // PickTarget (0x82639738) reads it before it calls for the character's matrix, as only a call among the operands does.
        float m_fRange;             // 0x47C
        float RetRange() const { return m_fRange; }
        // LaunchTarget multiplies the body's mass by this. Name ours.
        float m_fLaunchSpeed;   // 0x480
        float m_fUnknown484;   // 0x484
        // 0x82637D50 holds the body this far above the character, and as far ahead of its own radius. Name ours.
        float m_fHoldHeight;   // 0x488
        // CD2 0x826369B0 compares a body's mass (float) against this. Name ours.
        float m_fTargetMassThreshold;   // 0x48C
        // CD2's TickUpdate (0x82635DF0) limits the gun's idle and cooldown timers to these. Names ours. Accessors, like
        // RetRange: with the members read directly the compiler swaps the operands of TickUpdate's second addition.
        float m_fRechargeDuration;   // 0x490
        float RetRechargeDuration() const { return m_fRechargeDuration; }
        float m_fCooldownDuration;   // 0x494
        float RetCooldownDuration() const { return m_fCooldownDuration; }
        float m_fUnknown498;   // 0x498: the cosine of an angle attribute
        bool m_bUnknown49C;    // 0x49C
        float m_fUnknown4A0;   // 0x4A0
        float m_fUnknown4A4;   // 0x4A4
        float m_fUnknown4A8;   // 0x4A8

        CD2_LAYOUT_CHECKS(cSucknBlowGunPrototype,
            CD2_SIZE(cSucknBlowGunPrototype, 0x4B0)
            CD2_OFFSET(cSucknBlowGunPrototype, m_PulseProfile, 0x3E0)
            CD2_OFFSET(cSucknBlowGunPrototype, m_vRawOffset, 0x460)
            CD2_OFFSET(cSucknBlowGunPrototype, m_vTargetPulseScale, 0x430)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fRange, 0x47C)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fUnknown4A0, 0x4A0)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fLaunchSpeed, 0x480)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fUnknown470, 0x470)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fTargetMassThreshold, 0x48C)
            CD2_OFFSET(cSucknBlowGunPrototype, m_fRechargeDuration, 0x490))
    };
}
#endif
