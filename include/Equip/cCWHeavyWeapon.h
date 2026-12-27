// STAND-IN: RuffKing names cCWWeapon as the base; CD2 constructor 0x8262FF78
// confirms that constructor chain. Descriptor 0x8262FE78 gives complete size 0xA20.
// Instance data beyond the recovered base is opaque; no field offsets are inferred from it.
#ifndef EQUIP_CCWHEAVYWEAPON_H
#define EQUIP_CCWHEAVYWEAPON_H
#include "Equip/cCWWeapon.h"
#include "fun_runtime/string.h"
namespace Equip
{
    class cCWHeavyWeapon : public cCWWeapon
    {
    public:
        // CD2 table 0x82013A38 extends the inherited interface at these slots.
        virtual void vf410();

        // CD2 0x8262FCA0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8262FCB0: restores this class's vtables, then calls the base destructor (out of line: derived destructors call it).
        virtual ~cCWHeavyWeapon();
        // Name and base from RuffKing. CD2: cCWHeavyWeapon::MakeNew (0x8262FC20) allocates 0x410 and calls this
        // constructor (0x82630920), which calls cCWWeaponPrototype's (0x82608930).
        class cCWHeavyWeaponPrototype : public cCWWeapon::cCWWeaponPrototype
        {
        public:
            // CD2 0x82630920: after cCWWeaponPrototype's constructor, clears both floats, builds the name from "" and
            // clears the five levels.
            cCWHeavyWeaponPrototype(const RWS::CAttributePacket &);
            // CD2 0x826309F8 (out of line: its deleting destructor and three others call it): destroys the name, then
            // calls ~cCWWeaponPrototype.
            virtual ~cCWHeavyWeaponPrototype();
            // CD2 own prototype table 0x82128168 overrides both packet handlers.
            virtual void HandleAttributes(const RWS::CAttributePacket &); // 1: 0x82630A78
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &); // 5: 0x82630C88

            // RuffKing's command ids (cCWHeavyWeapon::LoadParameterTypes); CD2's HandleAttributes (0x82630A78) switches
            // on the same eight.
            enum LoadParameterTypes
            {
                CMD_Explosive_Level1 = 0,
                CMD_Explosive_Level2 = 1,
                CMD_Explosive_Level3 = 2,
                CMD_Explosive_Level4 = 3,
                CMD_Explosive_Level5 = 4,
                CMD_PROJECTILE_VELOCITY = 5,
                CMD_PROJ_PROTO_NAME = 6,
                CMD_WeaponSoundVolume = 7
            };

            // The explosion level at the owner's explosives skill (1 to 5); accessor name ours.
            unsigned char RetExplosiveLevel(unsigned char nSkillLevel) const { return m_nExplosiveLevel[nSkillLevel - 1]; }

        protected:
            // RuffKing's members, in its order, 0x30 higher in CD2 (its base ends at 0x3E0 here, 0x3B0 there).
            float m_fInitProjectileVel;                 // 0x3E0
            float m_fWeaponSoundVolume;                 // 0x3E4
            Fun_Runtime::cString m_sProjectileName;     // 0x3E8
            unsigned char m_nExplosiveLevel[5];         // 0x404

            CD2_LAYOUT_CHECKS(cCWHeavyWeaponPrototype,
                CD2_SIZE(cCWHeavyWeaponPrototype, 0x410)
                CD2_OFFSET(cCWHeavyWeaponPrototype, m_fInitProjectileVel, 0x3E0)
                CD2_OFFSET(cCWHeavyWeaponPrototype, m_sProjectileName, 0x3E8)
                CD2_OFFSET(cCWHeavyWeaponPrototype, m_nExplosiveLevel, 0x404))
        };

        // CD2 factory 0x8262FC88 forwards only this, without a prototype argument.
        cCWHeavyWeapon();
        // CD2 0x8262FC78: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcCWHeavyWeaponClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x8262FBC0: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's (out of line there); CD2 expands it in IsTargetTooClose (0x82630658), IsTargetAreaClear
        // (0x826306F0) and the projectile launch (0x826301C8).
        unsigned char RetExplosiveLevelForOwner(const cNonGameBase *pOwner) const
        {
            unsigned char nSkillLevel = RetExplosivesSkillLevel(pOwner);
            return static_cast<cCWHeavyWeaponPrototype *>(m_pPrototype)->RetExplosiveLevel(nSkillLevel);
        }
    private:
        unsigned char m_unmodelledA10[0xA20 - 0xA10];
        // CD2: cCWHeavyWeapon's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        // Slot 18 holds cCWWeapon's Init (0x82608168): inherited, not declared here.
        virtual bool IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const; // 276: 0x82630658
        virtual bool IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const; // 277: 0x826306F0
        virtual bool IsTargetBlocked(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint, Fun_Runtime::Vec3 &vecHitPosition, cGameBase *&pBlocker, unsigned char &nCollisionFilterIndex) const; // 279: 0x82630770
    private:
        CD2_LAYOUT_CHECKS(cCWHeavyWeapon, CD2_SIZE(cCWHeavyWeapon, 0xA20))

    public:
        // CD2 table 0x82013A38 differs from cCWWeapon at these inherited slots.
    protected:
        virtual bool BeginAttack(); // slot 378: 0x82630030
    public:
        virtual bool GetTargetAttackPoint(Fun_Runtime::Vec3 &vTargetAttackPoint); // slot 404: 0x8262FF10
    };
}
#endif
