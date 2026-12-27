// STAND-IN: RuffKing names cWeapon as the base; CD2 constructor 0x8261E238
// confirms that constructor chain. Descriptor 0x8225D5D8 gives complete size 0x9C0.
// Instance data beyond the recovered base is opaque; no field offsets are inferred from it.
#ifndef EQUIP_CGRENADE_H
#define EQUIP_CGRENADE_H
#include "Equip/cWeapon.h"
#include "fun_runtime/safedeletablepointer.h"
#include "VFX/cParticleEffectInstance.h"
#include "Audio/cPhysicsBodyGameObject.h"
namespace Equip
{
    class cGrenade : public cWeapon
    {
    public:
        // CD2 constructor 0x8261E238 installs 427-slot table 0x82014DD0. Names/signatures of these slots remain unrecovered.
        // Burn/RuffKing name; CD2 slot 406 is overridden by the launch pad's launcher fallback.
        virtual void Launched(cGameBase *pAttacker); // primary slot 406
        virtual void vf407(); // primary slot 407
        // Reference signature; CD2 0x8261EE48 forwards to InitiateDetonation (0x8261EDC0).
        virtual void InitiateOrdinalDetonation(unsigned char); // primary slot 408
        void InitiateDetonation();
        virtual bool CanItemUseAmmo() const; // Primary slot 409; reference name, CD2 cloak override reads its prototype flag.
        virtual void vf410(); // primary slot 410
        // Slot 411 (CD2 0x8260AAA8) returns m_bDetonated, as RuffKing's inline HasDetonated does.
        virtual bool HasDetonated(); // primary slot 411
        virtual void vf412(); // primary slot 412
        // RuffKing name (inline there, cGrenade.h 0x826D17C8); CD2 0x8260AAB8 passes the ordinal to slot 408 and returns true.
        virtual bool Trigger(unsigned char nOrdinal); // primary slot 413 (cProxMine override 0x82620EB0 returns false)
        virtual void vf414(); // primary slot 414
        // Slot 415: the script method "RetDamageRadius" is registered (0x8261E148) as this slot's vcall thunk 0x8261F838;
        // cExplosiveGrenade's override (0x8261DAD0) returns a float.
        virtual float RetDamageRadius() const; // primary slot 415 (RuffKing: const)
        virtual void vf416(int); // primary slot 416
        // RuffKing's RetSTATE_Detonating pair. MSVC gives the later-declared overload the lower slot: the const one is 417,
        // the non-const one 418 (CD2 slot 331 calls 0x688 from its non-const IsDetonating).
        virtual Fun_Runtime::State *RetSTATE_Detonating(); // primary slot 418
        virtual Fun_Runtime::State *RetSTATE_Detonating() const; // primary slot 417
        // CD2 table 0x82123EA0 has exactly the three State slots; its methods are 0x8261DFD0/0x8261E010/0x8261DFF0.
        class STATE_Detonating : public Fun_Runtime::State
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *);
            virtual void EndState(Fun_Runtime::cStateMachine *);
            virtual void Process(Fun_Runtime::cStateMachine *);
            CD2_LAYOUT_CHECKS(STATE_Detonating, CD2_SIZE(STATE_Detonating, 8))
        };
        static Fun_Runtime::State *StaticRetSTATE_Detonating();
        virtual void BeginDetonation(); // primary slot 419 (RuffKing name; CD2 0x8261DFD0 calls it)
        virtual void ProcessDetonation(); // primary slot 420 (RuffKing name)
        virtual void EndDetonation(); // primary slot 421 (RuffKing name)
        virtual void vf422(); // primary slot 422
        virtual void vf423(); // primary slot 423
        // Reference order: BeginFuseDelay follows SetupForDetonation, at CD2 primary slot 424.
        virtual void BeginFuseDelay();
        virtual void vf425(); // primary slot 425
        virtual void vf426(); // primary slot 426
        CHARACTER::cCharacter *RetCharacterLauncher(); // CD2 0x8261EBA8; reference name/signature

        // CD2 0x8261DFC0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8261E460 (out of line: cExplosiveGrenade's and cCloakingDevice's destructors call it).
        virtual ~cGrenade();
        // Name and base from RuffKing. CD2: cGrenade::MakeNew (0x8261DF40) allocates 0x370 and calls this constructor
        // (0x8261F758), which calls cWeaponPrototype's (0x8260A370).
        class cGrenadePrototype : public cWeapon::cWeaponPrototype
        {
        public:
            cGrenadePrototype(const RWS::CAttributePacket &);
            // Reference override; CD2 prototype slot 5 at 0x8261F7E8 returns Ret_OK.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            // CD2 boost-pack handler 0x8260AF80 forwards to this method at 0x82296B10.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            // RuffKing name; CD2 Slot13 (0x8261E5D8) reads the value into the instance's fuse time.
            int RetMaxFuseTime_msec() const { return m_nMaxFuseTime_msec; }

        private:
            // CD2 Slot13 (0x8261E5D8) reads this into the instance's m_nFuseTime_msec. RuffKing names it at 0x330.
            int m_nMaxFuseTime_msec;                    // 0x350
            unsigned char m_unmodelled354[0x370 - 0x354];

            CD2_LAYOUT_CHECKS(cGrenadePrototype,
                CD2_SIZE(cGrenadePrototype, 0x370)
                CD2_OFFSET(cGrenadePrototype, m_nMaxFuseTime_msec, 0x350))
        };

        // CD2 factory 0x8261DFA8 forwards only this, without a prototype argument.
        cGrenade();
        // CD2 0x8261DF98: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcGrenadeClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x8261DEE0: slot 1 of the registered-class table the constructor (0x8261E238) installs.
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
    protected:
        // RuffKing names; CD2 keeps RuffKing's order 0x20 bytes earlier (IsLive 0x8260AAB0 reads 0x8C4, HasDetonated
        // 0x8260AAA8 reads 0x8C5; the destructor 0x8261E460 releases the trail effect at 0x8CC and destroys the
        // launcher pointer at 0x8E0 and the physics audio object at 0x8F0, in RuffKing's member order).
        float m_fLastGrenadeSoundTime;
        bool m_bLive;
        bool m_bDetonated;
        int m_nFuseTime_msec;                       // 0x8C8
        VFX::cParticleEffectInstance *m_pTrailVFX;  // 0x8CC
        // Reference names/order, 0x20 bytes earlier in CD2. BeginFuseDelay (0x8261F440)
        // sets m_bStartTimer at +0x8DC; the constructor initializes the preceding trail fields.
        bool m_bTrailFadeOut;                      // 0x8D0
        float m_fTrailFadeTime;                    // 0x8D4
        float m_fTrailTimer;                       // 0x8D8
        bool m_bStartTimer;                        // 0x8DC
    protected:
        // Reference name/type; CD2 Launched (0x8260E788) reads the safe-pointer payload at +0x8EC.
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacter> m_pCharacterLauncher;
    protected:
        Audio::cPhysicsBodyGameObject m_GrenadePhysicsAudio;    // 0x8F0
        unsigned char m_unmodelled9B8[0x9C0 - 0x9B8];
        // CD2: cGrenade's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // CD2 cGrenade table 0x82014DD0 slot 6: 0x822F4390.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // Same table, slot 18: 0x8261E380.
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x8261F1F8
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x8261F060
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x8261C148 (folded with cCWSatchelCharge's identical override)
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint); // 158: 0x82277CE8
        virtual bool CanChangeActivatorOnCollision(); // 166: 0x827E56A8
        virtual void ImpactAudio(float fDeltaVelocity); // 258: 0x8261F348
        virtual void ScrapeAudio(float fRelativeVelocity); // 259: 0x8261F360
        virtual void PickUpAudio(); // 260: 0x8261F378
        virtual void WaterEntryAudio(float); // 261: 0x8261F390
        virtual void WaterExitAudio(float); // 262: 0x8261F3E8
        virtual bool IsTargetInRange(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const; // 275: 0x8261F528
        virtual void TriggerEnterWater(float fWaterLevel); // 284: 0x8261F1A0
        virtual bool ShouldClearActivator(); // 300: 0x8261F588
        virtual void SetStatus(Equip::cEquipment::EQUIP_STATUS); // 316: 0x8261EEF8
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x8261F5F0
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x82396118
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x82889198
    private:
        // CD2: cGrenade's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool IsLive(); // 330: 0x8260AAB0
        virtual bool IsDetonating(); // 331: 0x8260AAF8
        virtual bool PickUpRequested(cGameBase *pOwnerTest); // 336: 0x8261EE50
        virtual bool CanReleaseNetOwnershipOnInitMsg() const; // 349: 0x8261F720
    private:
        CD2_LAYOUT_CHECKS(cGrenade, CD2_SIZE(cGrenade, 0x9C0) CD2_OFFSET(cGrenade, m_bLive, 0x8C4) CD2_OFFSET(cGrenade, m_bDetonated, 0x8C5)
            CD2_OFFSET(cGrenade, m_pTrailVFX, 0x8CC) CD2_OFFSET(cGrenade, m_GrenadePhysicsAudio, 0x8F0)
            CD2_OFFSET(cGrenade, m_pCharacterLauncher, 0x8E0)
            CD2_OFFSET(cGrenade, m_bTrailFadeOut, 0x8D0)
            CD2_OFFSET(cGrenade, m_fTrailFadeTime, 0x8D4)
            CD2_OFFSET(cGrenade, m_fTrailTimer, 0x8D8)
            CD2_OFFSET(cGrenade, m_bStartTimer, 0x8DC))

    public:
        // CD2 table 0x82014DD0 differs from cWeapon at these inherited slots.
        virtual void InitMaxAmmo(); // slot 367: 0x823789C8
    protected:
        virtual void EndReloading(); // slot 388: 0x8261F2D8

    public:
        // CD2 table 0x82014DD0 differs from cWeapon at these inherited slots.
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // slot 13: 0x8261E5D8
        virtual void TickUpdate(float fDeltaTime); // slot 23: 0x821D0F58
    };
}
#endif
