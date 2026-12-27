// CD2 constructor 0x82635628 confirms the shared base constructor chain.
#include "Equip/cCWWeapon.h"
#include "Equip/cPulse.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/vectorip.h"
#include "Havok/hkPhantom.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cNetDynamicBody.h"
#include "PHYSICS/cBody.h"
#include "VFX/cParticleEffectInstance.h"
// unknown::cSucknBlowGun (Crackdown 2): STAND-IN: constructor-confirmed base; remaining instance fields are not modelled.
// StaticCreateClass (0x82635588) builds cClass(0x27418, "cSucknBlowGun", 0xDF0); 0xDF0 is the size its registrar gives.
#ifndef UNKNOWN_CSUCKNBLOWGUN_H
#define UNKNOWN_CSUCKNBLOWGUN_H

#include "fun_runtime/class.h"

namespace CHARACTER { class cCharacter; }

namespace unknown
{
    class cSucknBlowGun : public Equip::cCWWeapon
    {
    public:
        // CD2 0x82635628; the factory 0x82635558 forwards only this, without a prototype argument.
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
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);
        // CD2 slot 23 (0x82635DF0): the attack-state machine.
        virtual void TickUpdate(float fDeltaTime);
        // CD2 0x82636100 / 0x82637850: TickUpdate's work in states 1 and 2. Names ours.
        void UpdatePulling(float fDeltaTime);
        void UpdateHolding(float fDeltaTime);
        // CD2 slot 6 (0x82635BC0): cCWWeapon::Term, clears the target slots and releases the attack effects.
        virtual Fun_Runtime::RetVal Term();
        // CD2 0x82639528: clears all 32 target slots; when told to, also releases each slot's effect. Name ours.
        void ClearTargets(bool bReleaseEffects);
        // CD2 0x82636588: assigns the tracked body (and its owner character) or clears it. Name ours.
        void SetTarget(PHYSICS::cBody *pBody, const CHARACTER::cCharacter *pOwner);
        // CD2 slot 378 (0x82638810): arms the attack state while the weapon is idle in range.
        virtual bool BeginAttack();
        // Name ours; CD2 helper 0x82638230 that BeginAttack calls with the attack-mode value.
        void EnterAttackState(unsigned char state);
        // CD2 0x82638288/0x826383C0/0x82638640: the three per-state helpers EnterAttackState calls in order.
        // Names are ours; each is a switch on the byte state.
        void OnExitAttackState(unsigned char state);
        void OnEnterAttackState(unsigned char state);
        void OnUpdateAttackState(unsigned char state);
        // CD2 0x82638950: builds this weapon's world matrix through slot 406 and returns its translation row.
        // Name ours.
        Fun_Runtime::Vec3 RetWorldPosition();
        // CD2 0x82638FD8 (primary slot 406): cCWWeapon's override, then the prototype's raw offset.
        virtual void vf406(Fun_Runtime::Mtx *pMtx);
        // CD2 0x82638860: per-state target update, then the pulse subobject's Update. Name ours.
        void UpdateAttackStateEffects();
        // CD2 0x82638D80 / 0x82639020 / 0x82638EA0: per-state helpers the update calls. Names are ours.
        bool UpdateTargetState(PHYSICS::cBody *pBody, VFX::cParticleEffectInstance **pEffect);
        void UpdatePulseAim();
        void UpdatePulseTarget();
        // CD2 0x82638A00: applies a pulse position to the tracked effect. Name ours.
        bool UpdateTargetEffect(const Fun_Runtime::Vec3 &position, VFX::cParticleEffectInstance **pEffect);
        // CD2 0x82638BD8: the body's pulse-target position. Name ours.
        Fun_Runtime::Vec3 RetPulseTargetPosition(PHYSICS::cBody *pBody);
        // CD2 0x82639918: the tracked body's position plus the target offset, or the offset alone. Name ours.
        Fun_Runtime::Vec3 RetTargetPosition();
        // CD2 0x82636868: the direction from the character to its aim point. Takes no gun. Name ours.
        static void GetAimDirection(Fun_Runtime::Vec3 &vDirection, CHARACTER::cCharacter *pCharacter, PHYSICS::cBody *pIgnore);
        // CD2 0x82637EE8: throws the tracked body along the aim direction and lets it go. Name ours.
        void LaunchTarget();
        // CD2 0x82639A00: starts the pulse from the muzzle. Name ours.
        void StartPulse(CHARACTER::cCharacter *pOwner, const Fun_Runtime::Vec3 &vDirection);
        // CD2 0x82638048: releases a held body that the local player's gun does not track. Takes no gun. Name ours.
        static void ReleaseUntrackedBody(PHYSICS::cBody *pBody);
        // CD2 0x82639180: feeds a pulse position to the pulse subobject. Name ours.
        void UpdatePulseTargetPosition(const Fun_Runtime::Vec3 &position);
        // CD2 0x82639738: the body under the owner's aim, or none and the point at the gun's range. Name ours.
        PHYSICS::cBody *PickTarget(Fun_Runtime::Vec3 &vPosition);
        // CD2 0x82637D50: where the body is held in front of the character, and its radius. Name ours.
        void GetHoldPosition(Fun_Runtime::Vec3 &vPosition, float &fRadius, PHYSICS::cBody *pBody);
        // CD2 0x82639400: clears one target slot - its body pointer and its particle effect. Name ours.
        void RemoveTarget(int index);
        // CD2 0x82635A00: returns the tracked net body's replicated object ID, or zero. Name ours.
        unsigned int RetTargetObjectID();
        // CD2 0x826358C0: applies a replicated state mask (RetReplicatedStateMask's format) and target ID. Name ours.
        void ReplicateAttackState(unsigned char nStateMask, unsigned int nTargetID);
        // CD2 0x82635A80: combines the attack-state bit with the tracked body's replication type. Name ours.
        unsigned char RetReplicatedStateMask();
        // CD2 0x82639298: finds or allocates the body's slot in the 32-entry target array. Name ours.
        int FindOrAddTarget(PHYSICS::cBody *pBody);
        int FindTarget(PHYSICS::cBody *pBody);
        // CD2 0x826369B0: target filter. Name ours.
        bool IsValidTarget(PHYSICS::cNetDynamicBody *pBody);
        // CD2 spawning initializer 0x82FD3FB8 names placement factory 0x82635558.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcSucknBlowGunClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        // CD2's TickUpdate (0x82635DF0) compares the state byte with its previous value at the end of the frame, and
        // counts each timer up to its prototype limit: the first while idle, the second while cooling down (state 3).
        // The names are ours.
        unsigned char m_nAttackState;         // 0xA10
        unsigned char m_nPreviousAttackState; // 0xA11
        float m_fRechargeTime;                // 0xA14
        float m_fCooldownTime;                // 0xA18
        // CD2's constructor (0x82635628) builds the 0x70-byte pulse subobject here; 0x82638860 updates it.
        Equip::cPulse m_Pulse; // 0xA20
        // CD2's constructor and destructor store one safe-pointer vtable for this pointer and the 32 slots below, so
        // it points at a cBody too; 0x82635A00 tests its payload for a cNetDynamicBody. The name is ours.
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_pTarget; // 0xA90
        // CD2 0x82639298/0x82639400 walk 32 0x14-byte target slots based at +0xB50: each holds a particle
        // effect instance (0x82639400/0x82639528 release it) then a cSafeDeletablePointer<PHYSICS::cBody>.
        // The names are ours.
        struct cTargetSlot
        {
            VFX::cParticleEffectInstance *m_pEffect;                        // 0x00 (name ours)
            Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_Target;    // 0x04
            CD2_LAYOUT_CHECKS(cTargetSlot,
                CD2_SIZE(cTargetSlot, 0x14)
                CD2_OFFSET(cTargetSlot, m_pEffect, 0x00)
                CD2_OFFSET(cTargetSlot, m_Target, 0x04))
        };
        // CD2 0x82638288 (state 1) removes the phantom from the primary world and releases it. Names ours.
        hkPhantom *m_pPhantom; // 0xAA0
        // CD2's constructor (0x82635628) initializes this 32-pointer inline container with last_ = data_ (0xAC0);
        // 0x82638288 clears it. Name ours.
        Fun_Runtime::cVectorip<PHYSICS::cBody *, 32> m_TargetBodies; // 0xAB0
        // CD2's constructor clears this vector; 0x82639918 adds it to the tracked body's position. Name ours.
        Fun_Runtime::Vec3 m_vTargetOffset; // 0xB40
        cTargetSlot m_aTargets[32]; // 0xB50
        // CD2 0x82635BC0/0x826383C0 release these four attack effects, highest offset first.
        VFX::cParticleEffectInstance *m_apAttackEffects[4]; // 0xDD0 (name ours)
        // CD2 0x82638D80 selects the pulse-target route from this mode (0 or 1). Name ours.
        int m_nTargetUpdateMode; // 0xDE0
        unsigned char m_unmodelledDE4[0xDF0 - 0xDE4];

        CD2_LAYOUT_CHECKS(cSucknBlowGun,
            CD2_OFFSET(cSucknBlowGun, m_nAttackState, 0xA10)
            CD2_OFFSET(cSucknBlowGun, m_nPreviousAttackState, 0xA11)
            CD2_OFFSET(cSucknBlowGun, m_fRechargeTime, 0xA14)
            CD2_OFFSET(cSucknBlowGun, m_fCooldownTime, 0xA18)
            CD2_OFFSET(cSucknBlowGun, m_Pulse, 0xA20)
            CD2_OFFSET(cSucknBlowGun, m_pTarget, 0xA90)
            CD2_OFFSET(cSucknBlowGun, m_vTargetOffset, 0xB40)
            CD2_OFFSET(cSucknBlowGun, m_aTargets, 0xB50)
            CD2_OFFSET(cSucknBlowGun, m_apAttackEffects, 0xDD0)
            CD2_OFFSET(cSucknBlowGun, m_nTargetUpdateMode, 0xDE0)
            CD2_SIZE(cSucknBlowGun, 0xDF0))
    };
}

#endif // UNKNOWN_CSUCKNBLOWGUN_H

