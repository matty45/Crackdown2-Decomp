// STAND-IN: RuffKing cExplosiveGrenade derives from cGrenade and cExplosionCallback.
// CD2 constructor 0x8261D2E0 calls cGrenade's constructor and installs the callback
// at +0x9C0. Descriptor 0x8261D248 gives size 0x9D0; remaining data is opaque.
#ifndef EQUIP_CEXPLOSIVEGRENADE_H
#define EQUIP_CEXPLOSIVEGRENADE_H
#include "Equip/cGrenade.h"
#include "ExplosionManager/cExplosionCallback.h"
#include "ExplosionManager/eDetonationType.h"
#include "ExplosionManager/cExplosive.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/script_type_registrar.h"
namespace Equip
{
    class cExplosiveGrenade : public cGrenade, public ExplosionManager::cExplosionCallback
    {
    public:
        // CD2 table 0x82015480 extends the inherited interface at these slots: RuffKing's five, in its order and
        // signatures. Launched (0x8261D628) passes the attacker to 427 and its byte result to 428; 428 (0x8261D690)
        // stores the level into the explosive at +0x9C4; cCWSatchelCharge's 429 returns a halfword, and 431
        // (0x8261DB80) returns a detonation type.
        virtual unsigned char RetExplosiveLevelForOwner(const cNonGameBase *pOwner) const;
        virtual void SetExplosiveLevel(unsigned int nLevel);
        virtual unsigned short RetExplosionSurfaceID() const;
        virtual Fun_Runtime::Mtx RetExplosiveOrientation() const;
        virtual ExplosionManager::eDetonationType RetDetonationType() const;
    protected:
        // RuffKing's (out of line there); CD2's RetDamageRadius (0x8261DAD0) asks slot 427 for the owner's level.
        unsigned char RetExplosiveLevel() const { return RetExplosiveLevelForOwner(RetOwner()); }
    public:

        // CD2's cluster and shrapnel script-host tables share 0x82619670;
        // cGrenade's corresponding slot holds 0x8261DFC0.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8261D220: placement factory.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x8261D3F0: restores this class's vtables, then calls cGrenade's destructor.
        virtual ~cExplosiveGrenade();
        // CD2 0x8261D2E0, called by cClusterGrenade's placement factory with only this.
        cExplosiveGrenade();
        // Name and base from RuffKing. CD2: cExplosiveGrenade::MakeNew (0x8261D1B8) allocates 0x390 and calls this
        // constructor (0x821FE7C8), which calls cGrenadePrototype's (0x8261F758).
        class cExplosiveGrenadePrototype : public cGrenade::cGrenadePrototype
        {
        public:
            cExplosiveGrenadePrototype(const RWS::CAttributePacket &);
            // Reference override; CD2 prototype slot 5 at 0x8261DE88 returns Ret_OK.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            // The explosion level at the owner's explosives skill (1 to 5); accessor name ours.
            unsigned char RetExplosiveLevel(unsigned char nSkillLevel) const { return m_nExplosiveLevel[nSkillLevel - 1]; }

        private:
            // RuffKing's name (its 0x350); CD2's RetExplosiveLevelForOwner (0x8261DB40) indexes it by the skill level.
            unsigned char m_nExplosiveLevel[5];         // 0x370
            unsigned char m_unmodelled375[0x390 - 0x375];

            CD2_LAYOUT_CHECKS(cExplosiveGrenadePrototype,
                CD2_OFFSET(cExplosiveGrenadePrototype, m_nExplosiveLevel, 0x370)
                CD2_SIZE(cExplosiveGrenadePrototype, 0x390))
        };

        // CD2 0x8261D210: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcExplosiveGrenadeClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x8261D158: slot 1 of the registered-class table 0x82123D40 the constructor installs.
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual void NotifyDetonation(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
    protected:
        // RuffKing's members after the callback base, 0xA0 lower in CD2: SetExplosiveLevel (0x8261D690) stores the
        // level through +0x9C4, InitiateOrdinalDetonation (0x8261D490) the ordinal at +0x9CC.
        ExplosionManager::cExplosive *m_pExplosive;         // 0x9C4
        VFX::cParticleEffectInstance *m_pFuseDelayVFX;      // 0x9C8
        unsigned char m_nOrdinal;                           // 0x9CC
    private:
        // CD2: cExplosiveGrenade's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const; // 276: 0x82380B90
        virtual bool IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const; // 277: 0x8261DA58
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x821FE5B8
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x821FEA10
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x8288E730
    private:
        CD2_LAYOUT_CHECKS(cExplosiveGrenade, CD2_SIZE(cExplosiveGrenade, 0x9D0)
            CD2_OFFSET(cExplosiveGrenade, m_pExplosive, 0x9C4) CD2_OFFSET(cExplosiveGrenade, m_nOrdinal, 0x9CC))

    public:
        // CD2 table 0x82015480 differs from cGrenade at these inherited slots.
        virtual Fun_Runtime::RetVal Term(); // slot 6: 0x8229DF90
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // slot 18: 0x8261D5C0
        virtual void Launched(cGameBase *pAttacker); // slot 406: 0x8261D628
        virtual void InitiateOrdinalDetonation(unsigned char); // slot 408: 0x8261D490
        virtual float RetDamageRadius() const; // slot 415: 0x8261DAD0
        virtual void vf416(int); // slot 416: 0x8261D6A8
        virtual void BeginDetonation(); // slot 419: 0x8261D740
        virtual void vf423(); // slot 423: 0x8261D6E8
        virtual void BeginFuseDelay(); // slot 424: 0x8261DBC8
        virtual void vf425(); // slot 425: 0x8261DC90
    };
    // CD2 0x83839530, constructed by 0x82FCFB40; shared by derived grenade script-host tables.
    extern Fun_Runtime::cScriptTypeRegistrar<cExplosiveGrenade> cExplosiveGrenadeScriptRegistrar;
}
#endif
