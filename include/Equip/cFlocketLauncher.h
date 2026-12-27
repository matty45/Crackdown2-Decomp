#include "Equip/cCWHeavyWeapon.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// Equip::cFlocketLauncher (Crackdown 2): STAND-IN; derived storage is not modelled yet.
// Base cCWHeavyWeapon: CD2's inheritance registrar names it, and the destructor 0x82630FF0 calls cCWHeavyWeapon's (0x8262FCB0).
// StaticCreateClass (0x82630F08) builds cClass(0x605F, "cFlocketLauncher", 0xA30); 0xA30 is the size its registrar gives.
#ifndef EQUIP_CFLOCKETLAUNCHER_H
#define EQUIP_CFLOCKETLAUNCHER_H

#include "fun_runtime/class.h"
#include <string.h>

namespace Equip
{
    class cFlocketLauncher : public cCWHeavyWeapon
    {
    public:
        // Inline: CD2's placement factory (0x82630E30) calls cCWHeavyWeapon's constructor (0x8262FF78), then stores this
        // class's vptrs and clears the two fields below (RuffKing's names; 0xB0 lower in CD2).
        __forceinline cFlocketLauncher() : m_fAttackTime(0.0f), m_nBarrelID(0) {}
        // CD2 0x82630CF0: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x82630D00: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        // CD2 0x82630FF0.
        virtual ~cFlocketLauncher();
        // CD2 0x82630E20: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 spawning initializer 0x82FD33B0 names placement factory 0x82630e30.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Name, base and members from RuffKing, 0x30 higher in CD2 (its base ends at 0x410 here). CD2's MakeNew
        // (0x82630D60) allocates 0x430, calls cCWHeavyWeaponPrototype's constructor (0x82630920) and expands this one.
        class cFlocketLauncherPrototype : public cCWHeavyWeapon::cCWHeavyWeaponPrototype
        {
        public:
            __forceinline cFlocketLauncherPrototype(const RWS::CAttributePacket &packet)
                : cCWHeavyWeaponPrototype(packet)
            {
                m_fTansEndTime = 0.5f;
                m_fTransScale = 1.0f;
                m_fTransMax = -0.1f;
                m_fRotScale = 1.0f;
                m_nCentralID = 0xFF;
                m_bAnimate = true;
                memset(m_anBarrelID, 0xFF, sizeof(m_anBarrelID));
                m_bScale = false;
            }
            // CD2's deleting destructor (0x826317A8) stores this class's tables and calls ~cCWHeavyWeaponPrototype.
            virtual ~cFlocketLauncherPrototype() {}
            virtual void HandleAttributes(const RWS::CAttributePacket &);   // 1: 0x82631810
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &); // 5: 0x82631878

            unsigned char m_anBarrelID[3];          // 0x410
            unsigned char m_nCentralID;             // 0x413
            float m_fTansEndTime;                   // 0x414
            float m_fTransScale;                    // 0x418
            float m_fTransMax;                      // 0x41C
            float m_fRotScale;                      // 0x420
            bool m_bAnimate;                        // 0x424

            CD2_LAYOUT_CHECKS(cFlocketLauncherPrototype,
                CD2_SIZE(cFlocketLauncherPrototype, 0x430)
                CD2_OFFSET(cFlocketLauncherPrototype, m_anBarrelID, 0x410)
                CD2_OFFSET(cFlocketLauncherPrototype, m_fTansEndTime, 0x414)
                CD2_OFFSET(cFlocketLauncherPrototype, m_bAnimate, 0x424))
        };
        static const Fun_Runtime::cClass *ms_pcFlocketLauncherClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        float m_fAttackTime;                        // 0xA20
        unsigned char m_nBarrelID;                  // 0xA24
        unsigned char m_unmodelledA25[0xA30 - 0xA25];

        // CD2: cFlocketLauncher's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82631098
    private:
        CD2_LAYOUT_CHECKS(cFlocketLauncher,
            CD2_SIZE(cFlocketLauncher, 0xA30)
            CD2_OFFSET(cFlocketLauncher, m_fAttackTime, 0xA20)
            CD2_OFFSET(cFlocketLauncher, m_nBarrelID, 0xA24))

    public:
        // CD2 table 0x82128278 differs from cCWHeavyWeapon at these inherited slots.
        virtual bool BeginAttack(); // slot 378: 0x826315E8
    };
}

#endif // EQUIP_CFLOCKETLAUNCHER_H
