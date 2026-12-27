#include "fun_runtime/class.h"
// STAND-IN: RuffKing base order; CD2 subobjects at 0x250, 0x294; positional proxy starts at 0x420.
#ifndef CD2_PHYSICS_CDYNAMICBODY_H
#define CD2_PHYSICS_CDYNAMICBODY_H
#include "PHYSICS/cBody.h"
#include "PHYSICS/cIgnitable.h"
#include "Damage/damage_types.h"
#include "Havok/hkEntityActivationListener.h"
#include "fun_runtime/stringc.h"
#include "fun_runtime/safedeletablepointer.h"
namespace CHARACTER { class cCharacter; }
namespace PHYSICS
{
    class cBuoyancyAction;
    class cUsePathPhantom;
    class cDynamicBodyInteractionData;

    class cDynamicBody : public cBody, public cIgnitable, public hkEntityActivationListener
    {
    public:
        // RuffKing's enum; slot 245 returns it.
        enum eObjectHandle
        {
            eHANDLE_UNKNOWN = -2,
            eHANDLE_NONE = -1,
            eHANDLE_SMALL = 0,
            eHANDLE_MEDIUM = 1,
            eHANDLE_LARGE = 2,
            eHANDLE_MAX = 3
        };
        // CD2 0x82684BA8: placement factory.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x82684BD0 registered as RetIsOnFire; cIgnitable owns the flag.
        bool RetIsOnFire() const;
        // CD2 0x82684BC0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // Name and base from RuffKing. CD2's constructor (0x82686DD8) calls cBodyPrototype's (0x826845A8) and initializes
        // 0x1F0..0x27F; cVehiclePrototype's constructor (0x826D95B8) starts its own fields at 0x280, RuffKing's size.
        class cDynamicBodyPrototype : public cBody::cBodyPrototype
        {
        public:
            cDynamicBodyPrototype(const RWS::CAttributePacket &);
            // CD2 table 0x82131E40 (installed by the constructor 0x82686DD8) slot 1: 0x82686F98.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            // CD2 0x82686F00 (outside the scaffolded files): destroys m_strAudioType, then calls cGameBasePrototype's
            // destructor; cVehiclePrototype's destructor (0x826D9730) and four others call it.
            virtual ~cDynamicBodyPrototype();

        private:
            // RuffKing's name, type and offset.
            Fun_Runtime::cStringc m_strAudioType;   // 0x1F0
            unsigned char m_unmodelled20C[0x219 - 0x20C];
        public:
            // RuffKing's name and offset; cProp's RetCollidableQuality (0x8272F1A0) reads it through IsCritical.
            bool m_bIsCritical;                 // 0x219
        private:
            unsigned char m_unmodelled21A[0x280 - 0x21A];

            CD2_LAYOUT_CHECKS(cDynamicBodyPrototype,
                CD2_SIZE(cDynamicBodyPrototype, 0x280)
                CD2_OFFSET(cDynamicBodyPrototype, m_strAudioType, 0x1F0)
                CD2_OFFSET(cDynamicBodyPrototype, m_bIsCritical, 0x219))
        };

        // CD2 0x82684B50 builds the prototype above.
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x82684C80 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcDynamicBodyClass;
        // As cCharacter's: cGrappler::TickPullObject (0x826331C0) expands it.
        static __forceinline const Fun_Runtime::cClass &StaticRetClass() { return *ms_pcDynamicBodyClass; }
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual ~cDynamicBody();
        // CD2's cDynamicBody table (0x8200D058) holds its own class-name getter in slot 11 (0x8254FF00).
        virtual const char *RetClassName() const;
        virtual void entityDeactivatedCallback(hkEntity *);
        virtual void entityActivatedCallback(hkEntity *);
        // Primary slots 227..303: cDynamicBody's own virtuals. CD2's cDynamicBody table (0x8200D058, stored by the
        // constructor 0x82685050) has 304 slots. Names from RuffKing, whose
        // slots sit 29 higher; checked against the bodies in CD2's table. vfN (the slot index) marks the open ones.
        virtual bool IsActive();
        virtual void ApplyLinearImpulseHK(const hkVector4 &Force);
        virtual void ApplyAngularImpulseHK(const hkVector4 &Force);
        virtual void ApplyForceHK(float dt, const hkVector4 &Force);
        virtual void ApplyForceHK(float dt, const hkVector4 &Force, const hkVector4 &Vector);
        virtual void ApplyPointImpulseHK(const hkVector4 &Force, const hkVector4 &Vector);
        virtual void AddAngularVelocity(Fun_Runtime::Vec3 &Vel);
        virtual void ApplyAngularImpulse(const Fun_Runtime::Vec3 &Force);
        virtual void ApplyForce(float dt, const Fun_Runtime::Vec3 &Force, const Fun_Runtime::Vec3 &Vector);
        virtual void ApplyForce(float dt, const Fun_Runtime::Vec3 &Force);
        virtual void SetMass(float fMass);
        virtual float RetGravity();
        virtual bool CanUseBuoyancyAction();
        virtual float RetFwdMPH();
        virtual Damage::eDamageSubType RetDamageSubType();
        virtual unsigned char RetCollisionPriority();
        virtual void SetCollisionPriority(unsigned char nPriority);
        virtual bool HasHandle() const;
        virtual eObjectHandle RetHandleType() const;
        virtual const Fun_Runtime::Mtx RetHandle();
        virtual void InteractionPermittionGranted(cDynamicBodyInteractionData *pInteractionData);
        virtual void InteractionPermittionRefused(cDynamicBodyInteractionData *pInteractionData);
        virtual void InteractionMessage(cDynamicBodyInteractionData *pInteractionData);
        virtual bool IsCarriedByCharacter();
        // Slots 251/252 (0x82685B98/0x82685BA0) read and write the byte at 0x3FD, which cSucknBlowGun sets while it
        // holds the body; no reference build has them and the names are ours.
        // Reference SetCarriedByCharacter signature; cProp's 0x8272AB30 and
        // cVehicle's 0x826D4A40 compare its character argument with the local player.
        virtual bool IsHeldBySucknBlowGun() const;
        virtual void SetHeldBySucknBlowGun(bool bHeld);
        virtual CHARACTER::cCharacter *RetCarriedByCharacter();
        virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying);
        virtual void CarriedObjectBeingDeleted(cGameBase *pCarriedBody);
        virtual void InformCarrierOfDeletion();
        virtual void SetVisibility(bool bVisible);
        virtual void ImpactAudio(float fDeltaVelocity);
        virtual void ScrapeAudio(float fRelativeVelocity);
        virtual void PickUpAudio();
        virtual void WaterEntryAudio(float);
        virtual void WaterExitAudio(float);
        virtual bool ShouldWeGiveInteractPermission(cNonGameBase *pNonGameBase, cDynamicBodyInteractionData *pInteractionData);
        virtual void HandleInteraction(cNonGameBase *pNonGameBase, cDynamicBodyInteractionData *pInteractionData);
        virtual void HandleInteractionFinished(cNonGameBase *pNonGameBase, cDynamicBodyInteractionData *pInteractionData);
        // Reference name/signature; CD2 vehicle slot 266 searches the BODY part in this clump.
        virtual cFrame RetStartFrame(GameRenderer::cLODClump &pClump);
        virtual void vf267(); virtual bool IsSafePosition(hkTransform &Trans);
        virtual bool SetOnGround(hkTransform &Trans);
        virtual const hkShape *RetPtrShape() const;
        virtual void EnterGhostState()
        {
            m_bGhostState = true;
            SetRecentlyAffectedByExplosion(false);
        }
        virtual void LeaveGhostState();
        virtual void vf273();
        virtual Fun_Runtime::Vec3 RetAttackPosition(const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint, bool bCrouching) const;
        virtual bool IsTargetInRange(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        virtual bool IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        virtual bool IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        virtual bool IsTargetPathClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint) const;
        virtual bool IsTargetBlocked(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint, Fun_Runtime::Vec3 &vecHitPosition, cGameBase *&pBlocker, unsigned char &nCollisionFilterIndex) const;
        virtual bool vf280(const Fun_Runtime::Vec3 &vecPos);
        virtual void vf281(); virtual void vf282(); virtual bool CanBeCarriedBy(CHARACTER::cCharacter *pCharacter);
        // Reference names/signatures; CD2 character overrides consume the incoming water height in f1.
        virtual void TriggerEnterWater(float fWaterLevel);
        virtual void TriggerExitWater(float fWaterLevel);
        virtual void vf286();
        // 288 and 290 are RuffKing's ShouldHaveObjectPathPhantom and CreateObjectPathPhantom (consecutive there with
        // IsInObjectPathPhantom between): cVehicle's 290 (0x826D9408) stores a requested path phantom, as RuffKing's.
        virtual void UpdateObjectPathPhantom();
        virtual bool ShouldHaveObjectPathPhantom();
        virtual bool IsInObjectPathPhantom(cGameBase *pObject);
        virtual void CreateObjectPathPhantom();
        virtual void DeleteObjectPathPhantom();
        virtual bool IsInViewFrustum();
        // 295 and 296 are RuffKing's SpawnAttachedVFX and ReleaseAttachedVFX (consecutive there too): cVehicle's 295
        // (0x826D2F68) spawns the engine and fire-point effects when on fire, as RuffKing's does.
        virtual void EnterViewFrustum();
        virtual void LeaveViewFrustum();
        virtual void SpawnAttachedVFX();
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable);
        virtual void TerminateAttachedVFX(bool bTermNonCullable);
        virtual bool CanDoViewFrustumCheck();
        virtual void UpdateActivator();
        virtual bool ShouldClearActivator();
        virtual void UpdateCarryingCharacter();
        virtual void OnActivated();
        virtual void OnDeactivated();
        // RuffKing's inline query; CD2 inlines it into cVehicle's IsOkToInteract (0x826D6FC8).
        bool IsInWater() { return m_bInWater; }
        // RuffKing's inline (its out-of-line copy 0x8283F218); CD2's cProp::RetCollidableQuality inlines it.
        bool IsCritical()
        {
            return m_pPrototype ? static_cast<cDynamicBodyPrototype *>(m_pPrototype)->m_bIsCritical : false;
        }
        // RuffKing's RemoveDecal (out of line there); CD2's cProjectedDecal::Update (0x827A7498) expands it.
        void RemoveDecal() { --m_NumDecals; }
        // RuffKing's name (its UV-light damage effect calls it for a high impact, as CD2's 0x82605710 does); CD2 0x82686D50.
        bool RemoveTrajectoryAction();
    private:
        unsigned char m_unknown298[0x2D4 - 0x298];
        // RuffKing's name (its offset 0x3A8 lies later in its larger class); CD2's decal code counts here.
        unsigned int m_NumDecals;               // 0x2D4
        unsigned char m_unknown2D8[0x2DC - 0x2D8];
    protected:
        // RuffKing's names; CD2's inlined cVehicle::IsSufficientlyInWater reads them here.
        cBuoyancyAction *m_pBuoyancyAction;     // 0x2DC
    private:
        unsigned char m_unknown2E0[0x2F4 - 0x2E0];
    protected:
        bool m_bInWater;                        // 0x2F4
    private:
        unsigned char m_unknown2F5[0x2FE - 0x2F5];
    protected:
        // RuffKing's name; CD2's EnterGhostState (0x826862F8, inline: cEquipment's 0x82605B90 expands it) sets it.
        bool m_bGhostState;                     // 0x2FE
    private:
        unsigned char m_unknown2FF[0x380 - 0x2FF];
    protected:
        // RuffKing's name and type; cVehicle's CreateObjectPathPhantom (0x826D9408) stores it here.
        cUsePathPhantom *m_pObjectPathPhantom;  // 0x380
    private:
        unsigned char m_unknown384[0x3A0 - 0x384];
    protected:
        // RuffKing's name and type; CD2's cDynamicBody::SetCarriedByCharacter (0x82296004) links the pointer at +0x3A0,
        // and cVehicle/cHelicopter's HandleTryToExitInteractPermisiionQuery reads its carrier's state flag.
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacter> m_pCarryingCharacter; // 0x3A0
    private:
        unsigned char m_unknown3B0[0x420 - 0x3B0];
        // CD2: cDynamicBody's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x822C5828
        virtual bool EnterPhysicalState(); // 7: 0x82605A38
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x82729CA8
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x8272C228
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x82608298
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x8263ACD0
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82325CF8
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x8272A7F8
        virtual void LeavePhysicalState(); // 27: 0x821D0000
        virtual bool EnterRenderableState(eResourcesType); // 31: 0x822DC0B0
        // RuffKing's body (slot 296 is its ReleaseAttachedVFX); CD2's copy (0x8272A488) lies in cProp's object, as an
        // inline function's would.
        virtual void LeaveRenderableState() { cGameBase::LeaveRenderableState(); ReleaseAttachedVFX(false); } // 32
        virtual bool IsMovingEnoughForDeletion(); // 35: 0x82686238
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &); // 38: 0x82688148
        virtual Fun_Runtime::RetVal TermForReuse(); // 39: 0x82688198
        virtual Fun_Runtime::Vec3 RetPosition() const; // 46: 0x82686CE0
        virtual bool Slot55(); // 54: 0x826862F0
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x8237D638
        virtual void GetCenterPosition(Fun_Runtime::Vec3 *pCenter) const; // 101: 0x82686D08
        virtual void GetCenterOfMass(Fun_Runtime::Vec3 *pCenter) const; // 102: 0x82292150
        virtual float RetMass() const; // 107: 0x8236E830
        virtual void ZeroVelocities(); // 108: 0x82269868
        virtual void ForceLinearVelocity(Fun_Runtime::OldVec3 const &); // 109: 0x82687860
        virtual void ForceAngularVelocity(Fun_Runtime::Vec3 const &AngVel); // 111: 0x82209A98
        virtual void UpdateSimDetails(); // 114: 0x82685C48
        virtual void ApplyLinearImpulse(Fun_Runtime::Vec3 const &); // 115: 0x8229DA48
        virtual void ApplyPointImpulse(Fun_Runtime::Vec3 const &vImpulse, Fun_Runtime::Vec3 const &vPoint); // 117: 0x8223F228
        virtual float RetHeight() const; // 118: 0x82457988
        virtual float RetRadius() const; // 119: 0x82686D20
        virtual hkCollidable const *RetPtrCollidable() const; // 120: 0x82271ED0
        virtual const bool HasCollidable() const; // 121: 0x82686D28
        virtual void EventCollision(cBody *pOtherBody, const hkContactPoint *pContactPoint); // 158: 0x8272ADB0
        virtual void SetActivator(CHARACTER::cCharacterInterface *); // 159: 0x826865E0
        virtual void ClearActivator(); // 161: 0x82686560
        virtual CHARACTER::cCharacterInterface *RetActivator(); // 162: 0x826866B0
        virtual bool CanChangeActivatorOnCollision(); // 166: 0x8288FB78
        virtual void ActivateBody(); // 169: 0x82685878
        virtual void DeactivateBody(); // 170: 0x826858C0
        virtual bool SetCollisionFilter(int nNewFilter, bool bUpdateWorld, bool bUpdateDamageManager); // 183: 0x82346D60
        virtual int GetTOIthisframe(); // 204: 0x824579F0
        virtual void SetTOIthisframe(int nTOI); // 205: 0x824579F8
        virtual int GetHitByCarthisframe(); // 206: 0x82457A00
        virtual void SetHitByCarthisframe(int nHitByCar); // 207: 0x82457A08
        virtual int GetContactframe(); // 208: 0x82457A10
        virtual void SetContactframe(bool bContact); // 209: 0x82457A18
        virtual bool WasRecentlyAffectedByExplosion(); // 210: 0x82457A30
        // RuffKing's name; its cDynamicBody::EnterGhostState sets the ghost flag and calls this with false, as CD2's
        // (0x826862F8) calls slot 211.
        virtual void SetRecentlyAffectedByExplosion(bool); // 211: 0x822C5AB8
        virtual bool LaunchPadLaunch(const Fun_Runtime::Vec3 &vLaunch); // 216: 0x82685D20
        virtual bool LocateCollisionModel(cBodyCinfo *pConstructInfo, cColData *pData); // 217: 0x82604F40
    protected:
        // RuffKing's names and signatures; CD2 0x82685DC0 / 0x82686090 (outside the scaffolded files), which
        // cEquipment's CreateHavokPhysics/DeleteHavokPhysics call as RuffKing's do.
        void CreateBodyPhysics();
        void DeleteBodyPhysics();
    private:
        CD2_LAYOUT_CHECKS(cDynamicBody,
            CD2_SIZE(cDynamicBody, 0x420)
            CD2_OFFSET(cDynamicBody, m_NumDecals, 0x2D4)
            CD2_OFFSET(cDynamicBody, m_pBuoyancyAction, 0x2DC)
            CD2_OFFSET(cDynamicBody, m_bInWater, 0x2F4)
            CD2_OFFSET(cDynamicBody, m_bGhostState, 0x2FE)
            CD2_OFFSET(cDynamicBody, m_pObjectPathPhantom, 0x380)
            CD2_OFFSET(cDynamicBody, m_pCarryingCharacter, 0x3A0))
    };
}
#endif

