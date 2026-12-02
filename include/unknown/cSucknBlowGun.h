// CD2 constructor 0x82635628 confirms the shared base constructor chain.
#include "Equip/cCWWeapon.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cSucknBlowGun (Crackdown 2): STAND-IN: constructor-confirmed base; remaining instance fields are not modelled.
// StaticCreateClass (0x82635588) builds cClass(0x27418, "cSucknBlowGun", 0xDF0); 0xDF0 is the size its registrar gives.
#ifndef UNKNOWN_CSUCKNBLOWGUN_H
#define UNKNOWN_CSUCKNBLOWGUN_H

#include "fun_runtime/class.h"

namespace unknown
{
    class cSucknBlowGun : public Equip::cCWWeapon
    {
    public:
        // CD2 factory 0x82635558 forwards only this, without a prototype argument.
        cSucknBlowGun();
        // CD2 0x82635548: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x82635480 / 0x82635490: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 slot 390 (0x82638858) tail-calls cWeapon::InitiateReload.
        virtual bool InitiateReload();
        // CD2 slot 383 returns cWeapon's attack timer at +0x8B8.
        virtual float RetAttackDuration() const;
        // CD2 slot 18 (0x82635B58): cCWWeapon::Init, then the infinite-ammo fallback when it fails.
        virtual Fun_Runtime::RetVal Init(const GOM::cSpawner *);
        // CD2 slot 378 (0x82638810): arms the attack state while the weapon is idle in range.
        virtual bool BeginAttack();
        // Name ours; CD2 helper 0x82638230 that BeginAttack calls with the attack-mode value.
        void EnterAttackState(int state);
        // CD2 spawning initializer 0x82FD3FB8 names placement factory 0x82635558.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcSucknBlowGunClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        // CD2 0x82638810 reads the byte at +0xA10 and the float at +0xA14; the names are ours.
        bool m_bAttackArmed;    // 0xA10
        float m_fAttackRange;   // 0xA14

        CD2_LAYOUT_CHECKS(cSucknBlowGun,
            CD2_OFFSET(cSucknBlowGun, m_bAttackArmed, 0xA10)
            CD2_OFFSET(cSucknBlowGun, m_fAttackRange, 0xA14))
    };
}

#endif // UNKNOWN_CSUCKNBLOWGUN_H
