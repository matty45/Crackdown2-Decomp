#include "Equip/cCWHeavyWeapon.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// Equip::cRealNadeLauncher (Crackdown 2): STAND-IN; derived storage is not modelled yet.
// Base cCWHeavyWeapon: CD2's inheritance registrar names it, and the destructor 0x82634BE8 calls cCWHeavyWeapon's (0x8262FCB0).
// StaticCreateClass (0x82634B00) builds cClass(0x6067, "cRealNadeLauncher", 0xA20); 0xA20 is the size its registrar gives.
#ifndef EQUIP_CREALNADELAUNCHER_H
#define EQUIP_CREALNADELAUNCHER_H

#include "fun_runtime/class.h"

namespace Equip
{
    class cRealNadeLauncher : public cCWHeavyWeapon
    {
    public:
        // Inline: CD2's placement factory (0x82634A38) calls cCWHeavyWeapon's (0x8262FF78) constructor, then stores this class's vptrs.
        __forceinline cRealNadeLauncher() {}
        // RuffKing prototype name/base; CD2 Init is primary slot 5 (0x82635418).
        // CD2 MakeNew allocates 0x420 and initializes the three reference-named fields below.
        class cRealNadeLauncherPrototype : public cCWHeavyWeapon::cCWHeavyWeaponPrototype
        {
        public:
            // CD2 expands this derived construction into MakeNew over the out-of-line heavy-weapon base.
            __forceinline cRealNadeLauncherPrototype(const RWS::CAttributePacket &packet)
                : cCWHeavyWeaponPrototype(packet)
            {
                // CD2 initializes launch power before rotation, then the prototype pointer.
                m_fLaunchPower = 10.0f;
                m_fRandomLaunchRot = 1.0f;
                m_pNadePrototype = 0;
            }
            // CD2's deleting destructor (0x82635278) stores this class's tables and calls ~cCWHeavyWeaponPrototype.
            virtual ~cRealNadeLauncherPrototype() {}
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            GOM::cObjectPrototype *m_pNadePrototype;
            float m_fRandomLaunchRot;
            float m_fLaunchPower;
            CD2_LAYOUT_CHECKS(cRealNadeLauncherPrototype,
                CD2_SIZE(cRealNadeLauncherPrototype, 0x420)
                CD2_OFFSET(cRealNadeLauncherPrototype, m_pNadePrototype, 0x410)
                CD2_OFFSET(cRealNadeLauncherPrototype, m_fRandomLaunchRot, 0x414)
                CD2_OFFSET(cRealNadeLauncherPrototype, m_fLaunchPower, 0x418))
        };

        // CD2 0x82634928: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x82634938: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        // CD2 0x82634BE8.
        virtual ~cRealNadeLauncher();
        // CD2 0x82634A28: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 spawning initializer 0x82FD3B80 names placement factory 0x82634a38.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcRealNadeLauncherClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2: cRealNadeLauncher's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82634C90

    public:
        // CD2 table 0x82129248 differs from cCWHeavyWeapon at these inherited slots.
        virtual bool BeginAttack(); // slot 378: 0x82634C98
    };
}

#endif // EQUIP_CREALNADELAUNCHER_H
