#include "gom/object_prototype.h"
// CHARACTER::cCharacter (Crackdown 2): STAND-IN, sized to CD2. Only what matched code needs so far. Evidence:
//   - Size 0x2CC0: its StaticCreateClass builds cClass(0, "cCharacter", 0x2CC0); its constructor is 0x82543408.
//   - Bases: CD2 constructor 0x82543408 calls cCharacterMotion's (0x82308218) and constructs
//     cSatchelChargeTarget at +0x11F0 (table 0x82124730), agreeing with RuffKing's base order.
//     The inherited cIgnitable owns the fire flag at +0x261; cReplicatedClass owns m_nObjectID at +0x548.
//   - m_pTargeting (0x1524): cCwCharacterWrapper's constructor stores its TGT::cAiTargeting (0x2F40) there and its
//     PoiIF (0x2FA0) at 0x1528, RuffKing's m_pTargeting / m_pPoiIF pair (at 0x1534 / 0x1538 in RuffKing).
//   - m_eLODLevel (0x2812; RuffKing's unsigned char m_eLODLevel at 0x2822): cCharacterInterface's script method
//     "RetLODLevel" (0x8254E8C8) returns the character's byte at 0x2812, and cAiPlayer::ShouldTriggerFootStepEvent
//     (0x823EB518) compares it with 1, as RuffKing's does through RetLODLevel.
// Primary table 0x821130C8 has 452 slots; cCharacter adds 347..451 after cCharacterMotion's 347 slots.
// The script wrapper at 0x823EC048 calls slot 371, RetCharacterState in RuffKing.
#ifndef CHARACTER_CCHARACTER_H
#define CHARACTER_CCHARACTER_H

#include "CHARACTER/cCharacterMotion.h"
#include "Equip/cSatchelChargeTarget.h"
#include "CHARACTER/ePowerUp.h"
#include "TGT/cTargeting.h"
#include "CHARACTER/cActionManager.h"
#include "fun_runtime/vec3.h"
#include "cd2/layout.h"
namespace Anim { class cAnimationProfile; }
namespace RPG { class cExplosivesSkillProfile; class cSkillSet; }
namespace PLAYER { class cPlayer; }
namespace AI { class cAiPlayer; }

namespace CHARACTER
{
    class cCharacterProfile;
    class cStrengthSkillProfile;
    class cCharacter : public cCharacterMotion, public Equip::cSatchelChargeTarget
    {
    public:
        // CD2 spawning initializer 0x82FAD7A8 names placement factory 0x822643a0.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static const Fun_Runtime::cClass *ms_pcCharacterClass;
        // RuffKing's name. CD2's unoptimized cGrappler code (0x82631BE0 on) expands it: the class goes through a stack slot
        // of its own before IsA, which a direct read of the static member does not need.
        static __forceinline const Fun_Runtime::cClass &StaticRetClass() { return *ms_pcCharacterClass; }
        static Fun_Runtime::cClass &StaticCreateClass();
    private:
        unsigned char m_unmodelled11F8[0x1520 - 0x11F8];
    public:
        // RuffKing's m_pController: FreakBase::OnHeardSuspiciousSound (0x824ADBF0) passes it to IsEnemy and reads +0xAD.
        cCharacterInterface *m_pController;     // 0x1520
        // RuffKing's inline accessor: CD2 tests its result with a signed compare (0x8263E8AC), a member read with cmplwi.
        cCharacterInterface *RetController() const { return m_pController; }
        // RuffKing's name; CD2 0x82295DC0 returns m_pController when it is a player.
        PLAYER::cPlayer *RetPlayer() const;
        // RuffKing's virtual takes a cCharacter; CD2 expands this in cExplosionLevelInfo::IsTargetAreaClear (0x8263E7D0):
        // the other character's controller is tested by the caller, this one's here, and slot 109 of the interface asked.
        // Parameter type ours. The inline body is in CHARACTER/cCharacterInterface.h, which includes this header.
        bool IsFriend(cCharacterInterface *pController) const;
        // RuffKing's inline accessor.
        TGT::cTargeting *RetTargeting() const { return m_pTargeting; }
    protected:
        TGT::cTargeting *m_pTargeting;          // 0x1524
    private:
        unsigned char m_unmodelled1528[0x1530 - 0x1528];
        cActionManager m_ActionManager;
        unsigned char m_unmodelled1B30[0x27E4 - 0x1B30];
    protected:
        // RuffKing's name (0x27FC there, between 0x10 and 0x18 above CD2's fields here): cSucknBlowGun::StartPulse
        // (0x82639A00) compares it with 400 squared to decide whether to render the pulse.
        float m_fDistToPlayerSq;                // 0x27E4
    private:
        unsigned char m_unmodelled27E8[0x2812 - 0x27E8];
    protected:
        unsigned char m_eLODLevel;              // 0x2812
    private:
        unsigned char m_pad2813[0x2815 - 0x2813];
    public:
        // CD2 script getters 0x825430B0/0x825430C0 read bits 5/4. Byte name is ours. Public because
        // cPlayer::vf69 (0x827240B8) sets bit 0x80 through the character pointer.
        unsigned char m_flags2815;
        unsigned char m_pad2816[0x2CC0 - 0x2816];

    public:
        // STAND-IN: RuffKing names this nested prototype; CD2 MakeNew (0x82542FE0) allocates 0x330 bytes
        // and calls its out-of-line packet constructor at 0x8254D4C8. Additional fields remain unmodelled.
        class cCharacterPrototype : public cCharacterMotion::cCharacterMotionPrototype
        {
        private:
            unsigned char m_unmodelled280[0x330 - 0x280];
        public:
            cCharacterPrototype(const RWS::CAttributePacket &);
            // Reference order; CD2 player prototype table 0x82005568 retains
            // these eleven character-prototype slots at 14..24.
            virtual void SetCharacterProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetExplosivesProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetStrengthProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetAnimationProfile(unsigned char nLevel, const char *szProfileName);
            virtual const Anim::cAnimationProfile *RetAnimationProfile(unsigned char nLevel) const;
            virtual const cCharacterProfile *RetPtrProfile(unsigned char nLevel) const;
            virtual const RPG::cExplosivesSkillProfile *RetPtrExplosives(unsigned char nLevel) const;
            virtual const cStrengthSkillProfile *RetPtrStrength(unsigned char nLevel) const;
            virtual unsigned int RetSkeletonID(unsigned char nLevel) const;
            virtual float RetInitMinScale(unsigned char nLevel) const;
            virtual float RetInitMaxScale(unsigned char nLevel) const;

            CD2_LAYOUT_CHECKS(cCharacterPrototype,
                CD2_SIZE(cCharacterPrototype, 0x330))
        };

        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // Reference override; CD2 primary slot 70 uses 0x825442F8.
        virtual void TermClump();
        // CD2's cCharacter table 0x821130C8 holds 0x823A0738 in slot 7 and 0x823B4150 in slot 31; both override the
        // inherited cDynamicBody slots, so declaring them adds no slot.
        virtual bool EnterPhysicalState();
        virtual bool EnterRenderableState(eResourcesType);
        // Reference overrides; CD2 primary slots 284/285 use these character-specific implementations.
        virtual void TriggerEnterWater(float fWaterLevel); // 0x825473F0
        virtual void TriggerExitWater(float fWaterLevel); // 0x822E36E0
        // CD2 0x82542F70 / 0x82542F80: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // The character's cSatchelChargeTarget overrides (Burn declares all four); CD2's bodies are 0x82538060,
        // 0x82545A18, 0x82545C10 and 0x82545C18.
        virtual cGameBase *RetSatchelAttachObject();
        virtual Fun_Runtime::Mtx RetSCTransform(int nBoneID);
        virtual int RetSCBone(Fun_Runtime::Vec3 vPosition);
        virtual void OnAttachSatchelCharge(Equip::cCWSatchelCharge *pSatchel);
        // CD2 cReplicatedClass slot 23 (0x825430D0).
        virtual unsigned int GetMaxReplicatedFields() const;
        bool IsInGodMode() const;
        bool IsInfiniteAmmo() const;
        // CD2 0x82543058; RuffKing/Burn name it.
        bool IsUsingInfiniteAmmo();
        bool RetIsOnFire() const { return IsOnFire(); }
        unsigned char RetLODLevel() const { return m_eLODLevel; }
        float RetDistToPlayerSq() const { return m_fDistToPlayerSq; }
        TGT::cTargeting *RetTargeting() { return m_pTargeting; }
        cActionManager &RetActionManager() { return m_ActionManager; }
        const cActionManager &RetActionManager() const { return m_ActionManager; }
        Equip::cEquipment *RetEquipmentOfType(unsigned int type)
        {
            return m_ActionManager.RetCharacterStateInfo().RetInventory().RetItemWithEquipmentID(type);
        }
        Equip::cEquipment *RetRealCurrentPrimaryEquipment()
        {
            return m_ActionManager.RetCharacterStateInfo().RetInventory().RetPrimary();
        }
        // RuffKing's: the equipped turret's weapon if there is one, else the primary.
        Equip::cEquipment *RetCurrentPrimaryEquipment() { return m_ActionManager.RetEquipmentCurrentPrimary(); }
        // RuffKing's (out of line there); CD2 expands it, reading the state info's vehicle pointer at +0x1700
        // (cChaseBehaviour 0x824CEB38). Its state-info accessor is defined in Vehicle/cVehicle.h.
        Vehicle::cVehicle *RetVehicle() { return m_ActionManager.RetCharacterStateInfo().RetVehicle(); }
        // RuffKing's; CD2 0x82547610 releases one effect from the attached list (the body the
        // cCwTransCharacter skin-glow overrides call before forwarding).
        void RemoveEffect(VFX::cParticleEffectInstance **pVFX);
        // RuffKing's; CD2 0x825476A8 (22 callers; FreakBase::OnExit passes its acid-sack effect, as RuffKing's does).
        void TerminateEffect(VFX::cParticleEffectInstance **pVFX);
        // RetTarget is RuffKing's inline; the script-host form is ours. CD2's cChaseBehaviour calls the targeting's
        // slot 4 in PreUpdateAllStates (0x824CEC18) and its slot 5 in OnUpdateIdle (0x824CEE70) where RuffKing's
        // calls RetTarget in both.
        Fun_Runtime::cScriptHost *RetTargetScriptHost() { return m_pTargeting->RetTargetScriptHost(); }
        cGameBase *RetTarget() { return m_pTargeting->RetTarget(); }
        // RuffKing/Burn name it; CD2 0x82546808 returns m_pController when it IsA AI::cAiPlayer.
        AI::cAiPlayer *RetAiPlayer() const;

        // Inherited slots where CD2's table (0x821130C8) holds an address cCharacterMotion's (0x8200FA90) does not; names
        // and signatures are the bases'.
        virtual Fun_Runtime::RetVal Term();                     // 6: 0x82543E10
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype);                                  // 14: 0x8288FB78
        virtual bool Init(GOM::cObjectPrototype *pPrototype, const Fun_Runtime::Mtx &mTransform);                                  // 17: 0x82543BE8
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x82543C60
        virtual void UpdateRenderMatrix();                      // 26: 0x82233248
        virtual void Slot30();                                  // 30: 0x82545CA0
        virtual Fun_Runtime::RetVal TermForReuse();             // 39: 0x8226BDE8
        virtual void ForcePosition(Fun_Runtime::Vec3 &Pos);                                  // 41: 0x8239FD98
        virtual bool TestIsWithinRadius(Fun_Runtime::Vec2 vPos, float fRadiusSq);                                  // 60: 0x82291510
        virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity);   // 61: 0x82294E88
        virtual void vf71();                                    // 71: 0x82546950
        virtual void vf72();                                    // 72: 0x82546890
        virtual void vf73();                                    // 73: 0x827E56A8
        virtual void vf77();                                    // 77: 0x82235840
        virtual void GetAimMatrix(Fun_Runtime::Mtx &);          // 98: 0x82344500
        virtual void UpdateSimDetails();                                   // 114: 0x822EC870
        virtual GOM::cPointOfInterest *RetPointOfInterest(int nPoint); // 122: 0x82545F60
        virtual unsigned char RetNumPointsOfInterest();         // 123: 0x82264388
        virtual char RetPointOfInterestTier(int nPoint);         // 125: 0x82545F78
        virtual bool IsUsingTieredPointsOfInterest();            // 126: 0x822269F0
        virtual void SetUpPointsOfInterest();                    // 127: 0x82545F90
        virtual float RetApparentSize(Fun_Runtime::Vec3 const &ViewPoint) const; // 128: 0x82327A80
        virtual void EventTargeted(CHARACTER::cCharacter *pTargeter);                                   // 130: 0x823129A8
        virtual etHardLockType RetHardLockType() const;                                   // 131: 0x825482C8
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x82547838
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint);                                   // 158: 0x82546170
        virtual CHARACTER::cCharacterInterface *RetSelfActivator();                                   // 163: 0x82544D58
        virtual bool IsSelfActivated();                                   // 167: 0x8229FD40
        virtual bool IsSleeping();                                   // 168: 0x825461C0
        virtual int GetTOIthisframe();                                   // 204: 0x825444F8
        virtual void SetTOIthisframe(int nTOI);                                   // 205: 0x822FCC90
        virtual bool WasRecentlyAffectedByExplosion();                                   // 210: 0x827E56A8
        virtual void SetRecentlyAffectedByExplosion(bool);      // 211: 0x82580578
        virtual bool LaunchPadLaunch(const Fun_Runtime::Vec3 &vLaunch);                                   // 216: 0x82548150
        virtual bool HasHandle() const;                                   // 244: 0x82547D50
        virtual PHYSICS::cDynamicBody::eObjectHandle RetHandleType() const;                                   // 245: 0x82547DC8
        virtual void InteractionPermittionGranted(PHYSICS::cDynamicBodyInteractionData *pInteractionData);                                   // 247: 0x82544388
        virtual void InteractionPermittionRefused(PHYSICS::cDynamicBodyInteractionData *pInteractionData);                                   // 248: 0x82544400
        virtual void InteractionMessage(PHYSICS::cDynamicBodyInteractionData *pInteractionData);                                   // 249: 0x82544478
        virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying); // 254: 0x82394258
        virtual void CarriedObjectBeingDeleted(cGameBase *pCarriedBody);                                   // 255: 0x82547E40
        virtual bool CanBeCarriedBy(CHARACTER::cCharacter *pCharacter);                                   // 283: 0x822EDAE8
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x82545E78
        virtual void TerminateAttachedVFX(bool bTermNonCullable); // 297: 0x82545E18
        virtual bool CanDoViewFrustumCheck();                                   // 298: 0x8288FB78
        virtual void UpdateActivator();                                   // 299: 0x825446A8
        virtual bool ShouldClearActivator();                                   // 300: 0x8229D728
        virtual bool GetReplicatedPhysicalState();              // 308: 0x8254A1D8
        virtual void vf317();                                   // 317: 0x82346870
        virtual void vf318();                                   // 318: 0x82538048
        virtual void vf320();                                   // 320: 0x825466F8
        virtual void vf322();                                   // 322: 0x82537FB0
        virtual void vf323();                                   // 323: 0x825462E0
        virtual void vf324();                                   // 324: 0x821FF158
        virtual void vf327();                                   // 327: 0x82538020
        virtual void vf328();                                   // 328: 0x82538020
        virtual void vf329();                                   // 329: 0x82538028
        virtual void vf330();                                   // 330: 0x82538040
        virtual void vf333();                                   // 333: 0x82538068
        virtual void vf334();                                   // 334: 0x82538070
        virtual float vf335() const;                            // 335: 0x82546888
        virtual void vf340();                                   // 340: 0x82538010
        // Secondary-table slots where cCharacter's constructor (0x82543408) installs an address cCharacterMotion's
        // (0x82308218) table does not hold there.
        virtual void HandleEvents(RWS::CMsg &);                 // CEventHandler 5: 0x825444F0
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const; // cScriptHost 1: 0x8222E998
        virtual const char *RetName() const;                    // cScriptHost 4: 0x822924A8
        virtual void OnEnterNetRoleAuthority(etNetRole);        // cNetRoleObject 2: 0x82548430
        virtual void OnEnterNetRoleSimulated(etNetRole);        // cNetRoleObject 3: 0x82548988
        virtual float RetCatchFireTime() const;                 // cIgnitable 1: 0x82346F08
        virtual bool CanCatchFireOnTouch() const;               // cIgnitable 7: 0x8288FB78
        virtual float RetFireDamageModifier() const;            // cIgnitable 8: 0x825471F8
        virtual float RetTimeTillCatchFire() const;             // cIgnitable 9: 0x825471E8
        virtual void EventTriggerStartFire(CHARACTER::cCharacter *); // cIgnitable 10: 0x825470A8
        virtual void EventTriggerEndFire();                     // cIgnitable 12: 0x82547188
        virtual void CalculateRelevancy(int);                   // cReplicatedClass 2: 0x826DC898
        virtual void CalculateLOD(int);                         // cReplicatedClass 3: 0x82548368
        virtual void ReplicateHeaderData();                     // cReplicatedClass 10: 0x8254A140
        // The six pure slots of cCharacterMotion are implemented by CD2's cCharacter table.
        // CD2 cCharacter's table 0x821130C8 holds its InitVariables at slot 314 (0x822EED58).
        virtual void InitVariables() override;
        virtual void vf341(); virtual void vf342(); virtual void vf343();
        virtual void vf344(); virtual void vf345(); virtual void vf346();
        // Remaining own virtual names are unrecovered; slot-number placeholders preserve the evidenced order.
        // RuffKing's first own cCharacter virtual; CD2 player override 0x82538890 guards it with network role.
        virtual bool CanUpdate();
        virtual void vf348();
        virtual void vf349();
        virtual void vf350();
        virtual void vf351();
        virtual void vf352();
        virtual void vf353();
        // 354..359: RuffKing's six speeds, in its order (its slots 318..323; CD2's bodies return the state's
        // floats at 0xA0, 0xA4, 0xA4, 0xAC, 0xBC and 0xC0). cCharacterEntityIF::SetMovementType (0x823F3650) reads
        // them in pairs, as RuffKing's.
        virtual float RetMinWalkSpeed() const;
        virtual float RetMaxWalkSpeed() const;
        virtual float RetMinRunSpeed() const;
        virtual float RetMaxRunSpeed() const;
        virtual float RetMinSprintSpeed() const;
        virtual float RetMaxSprintSpeed() const;
        virtual void vf360();
        virtual void vf361();
        virtual void vf362();
        virtual void vf363();
        virtual void vf364();
        virtual void vf365();
        virtual void vf366();
        virtual void vf367();
        virtual void vf368();
        virtual void vf369();
        virtual void SetCharacterState(int); // CD2 primary slot 370 (RuffKing: SetCharacterState(__int32))
        virtual unsigned int RetCharacterState(); // CD2 primary slot 371
        virtual void vf372();
        virtual void vf373();
        virtual void vf374();
        // Reference sequence after RetCharacterState (371): animation-profile hooks, then this index setter.
        // CD2 script wrapper 0x823F3370 calls primary slot 375.
        virtual void SetCharacterStateProfileFromIndex(unsigned int);
        virtual void vf376();
        virtual void vf377();
        virtual void vf378();
        // RuffKing's slot order between SetCharacterStateProfileFromIndex and RetActualSkill.
        // CD2 0x822EDE50 returns the skill set; 0x825304D8 reads its post-transform skill byte.
        virtual RPG::cSkillSet *RetSkillSet();
        // Burn's RetActualSkill immediately precedes RetSkill; CD2 player override is 0x82539078.
        virtual char RetActualSkill(unsigned int skill) const;
        virtual char RetSkill(unsigned int skill) const;
        virtual bool IsSkillAndBonusMaxed(unsigned int skill) const;
        virtual bool IsSkillMaxed(unsigned int skill) const;
        // CD2 player override 0x825381E8 forwards this unsigned skill query to its skill set.
        virtual bool vf384(unsigned int skill) const;
        virtual void vf385();
        virtual void vf386();
        virtual void vf387();
        virtual void vf388();
        // CD2 player override 0x8253BC18 returns its ground position with w = 1; RuffKing names the slot.
        virtual Fun_Runtime::Vec3 RetGroundPositionForMoveTo() const;
        virtual void vf390();
        virtual bool IsTransformationRequired() const;
        // RuffKing/Burn name this slot; CD2 player override 0x82538A60 scans the post-transform skills.
        virtual unsigned char RetTransformLevel() const;
        virtual unsigned char RetAthleticLevel() const;
        virtual unsigned char RetExplosivesLevel() const;
        virtual unsigned char RetStrengthLevel() const;
        virtual void vf396();
        virtual unsigned char RetFirearmsLevel() const;
        virtual bool vf398();
        virtual void vf399();
        virtual void vf400();
        virtual void vf401();
        virtual void vf402();
        virtual void vf403();
        virtual bool IsInDeathLimbo() const;
        virtual void vf405();
        // CD2 player overrides 0x82538220/0x82538228 load/store one unsigned
        // byte. The slot names and the byte's semantic meaning remain unrecovered.
        virtual unsigned char vf406() const;
        virtual void vf407(unsigned char value);
        virtual void vf408();
        virtual void SetKilledByFriendly(bool);
        virtual void vf410();
        virtual void vf411();
        virtual void vf412();
        virtual void vf413();
        virtual bool IsPowerUpActive(ePowerUp);
        // RuffKing's name: cTagGameMode::OnPickupCollected (0x82852CD0) calls this slot with invulnerability and its time.
        virtual void ActivatePowerUp(ePowerUp nPowerUp, unsigned int nTime_ms, bool);
        virtual void vf416();
        virtual void vf417();
        virtual void vf418();
        virtual void vf419();
        virtual void vf420();
        virtual void vf421();
        virtual void vf422();
        virtual void vf423();
        virtual void vf424();
        virtual void vf425();
        virtual void vf426();
        virtual void vf427();
        virtual void vf428();
        virtual void vf429();
        virtual void vf430();
        virtual void vf431();
        virtual void vf432();
        virtual void vf433();
        virtual void vf434();
        virtual void vf435();
        virtual void vf436();
        virtual void vf437();
        virtual void vf438();
        virtual void vf439();
        virtual void vf440();
        // Slots 441/442: Burn's RetReplicatedBehaviourState/ForceReplicatedBehaviourState (consecutive there);
        // cCwCharacter's overrides (0x8253F4C8/0x8253F4D0) read and write its byte at 0x2CC8.
        virtual unsigned char RetReplicatedBehaviourState() const;
        virtual void ForceReplicatedBehaviourState(unsigned char nState);
        virtual void vf443();
        // Reference name/signature; CD2 player override 0x8253E1A0 stores the ID and resets its timer.
        virtual void SetLastVehicleHitID(unsigned int nVehicleID);
        virtual unsigned int RetLastVehicleHitID() const;
        virtual void vf446();
        virtual void vf447();
        // RuffKing/Burn name this slot; CD2 player override 0x8253A418 guards it with its replicated-weapon flag.
        virtual bool IsProxyPrimaryEquipVisible();
        virtual void vf449();
        virtual void ResetReplicatedVariables(); // 450: 0x8236EB40
        virtual void vf451();
        // Constructor 0x82543408's replication table (0x82113810) overrides the two slots cNetDynamicBody leaves pure.
        virtual bool IsSequential() const; // cReplicatedClass 6: 0x827E56A8
        virtual bool IsOwnedLocally(); // cReplicatedClass 14: 0x82537F88

        CD2_LAYOUT_CHECKS(cCharacter,
            CD2_SIZE(cCharacter, 0x2CC0)
            CD2_OFFSET(cCharacter, m_nObjectID, 0x548)
            CD2_OFFSET(cCharacter, m_pController, 0x1520)
            CD2_OFFSET(cCharacter, m_pTargeting, 0x1524)
            CD2_OFFSET(cCharacter, m_ActionManager, 0x1530)
            CD2_OFFSET(cCharacter, m_fDistToPlayerSq, 0x27E4)
            CD2_OFFSET(cCharacter, m_eLODLevel, 0x2812)
            CD2_OFFSET(cCharacter, m_flags2815, 0x2815))
    };
}

#endif // CHARACTER_CCHARACTER_H
