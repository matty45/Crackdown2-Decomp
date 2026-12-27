// Hierarchy correction: the CD2 interfaces at 0x120, 0x250, 0x294, 0x420,
// 0x510, 0x7A0, 0x7A4 and 0x7AC are now modelled; the historical direct-base
// stand-in described below is superseded.
// Prop::cProp and Prop::cProp::cPropPrototype (Crackdown 2): STAND-INS, sized to CD2. Only what derived props need so
// far. Evidence:
// - cProp is 0xE30 bytes: its registrar (0x82FF5298) registers the class with size 0xE30, and cTrafficLight's first own
//   field (a long long) sits at 0xE30 (cTrafficLight's constructor, 0x82747470).
// - Bases: PHYSICS::cNetDynamicBody (CD2 size 0x7A0, descriptor 0x82687E38), ExplosionManager::cExplosionCallback,
//   AI::cDynamicObstacleOwner and Equip::cSatchelChargeTarget follow the reference order. CD2's constructor
//   0x82337808 confirms their subobjects and the 341-slot primary interface; only cProp's own fields remain opaque.
// - UpdateRenderMatrix is primary vtable slot 26. cProp's vtable (0x8200DFC8) holds 0x826DA5B8 there; that function
//   first calls 0x82683DC0, slot 26 of PHYSICS::cBody's vtable, which copies the body matrix into the frame's render
//   matrix buffer, then updates the objects attached to the body. RuffKing's cProp overrides UpdateRenderMatrix
//   (protected), as does cTrafficLight. 0x826DA5B8 lies in cVehicle's code and the vehicle vtables use it too: cProp's
//   override and cVehicle's are byte-identical and the linker folded them (ICF), so the name here is cProp's.
// - cPropPrototype is 0x4F0 bytes: cProp's MakeNew (0x82729378) allocates 0x4F0 bytes and calls the constructor
//   0x8272D390 with the packet; cTrafficLight's prototype (0x510 bytes) calls the same constructor.
#ifndef PROP_CPROP_H
#define PROP_CPROP_H

#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "rws/attributes.h"
#include "Prop/tAttachedEffect.h"
#include "Prop/tAttachedVFXPoint.h"
#include "cd2/layout.h"
#include "PHYSICS/cNetDynamicBody.h"
#include "ExplosionManager/cExplosionCallback.h"
#include "AI/cDynamicObstacleOwner.h"
#include "Equip/cSatchelChargeTarget.h"
#include "gom/object_prototype.h"
#include "Audio/cPhysicsBodyGameObject.h"
#include "Prop/cPropDamageManager.h"
#include "Havok/hkMotion.h"
#include "Havok/hkCollidableQualityType.h"
#include "Prop/cPropCollisionManager.h"
#include "AI/cCoverPoint.h"
#include "fun_runtime/safedeletablepointer.h"
#include "Trigger/cTriggerManager.h"
#include "fun_runtime/randgen.h"

namespace Vehicle { class cHelicopter; }
namespace ExplosionManager { class cExplosive; }
namespace VFX { class cGlobalLight; }
namespace GameRenderer { class cNodeInfo; }
namespace Activity { class cGlobalLightPropSpawnPoint; }

namespace Prop
{
    // The name is ours: CD2 0x8373BB1C, which cProp::RetHardLockTargetDelay (0x8272D2B0) returns.
    extern float g_fPropHardLockTargetDelay;
    // RuffKing's prop motion types (cProp.h).
    enum eMotionType
    {
        eMT_FIXED = 0,
        eMT_FIXEDUNTILBROKEN,
        eMT_DYNAMIC,
        eMT_MAX,
    };

    // RuffKing's struct and table (a static of each object that includes it): the Havok motion of each motion type. The
    // values are CD2's (0x83099268, which SetMotion reads).
    struct tPropMotionDesc
    {
        hkMotion::MotionType nMotionType;               // 0x0
        hkCollidableQualityType nQualityType;           // 0x4
    };
    static tPropMotionDesc s_aPropMotionDesc[eMT_MAX] =
    {
        { hkMotion::MOTION_FIXED, HK_COLLIDABLE_QUALITY_FIXED },
        { hkMotion::MOTION_KEYFRAMED, HK_COLLIDABLE_QUALITY_KEYFRAMED },
        { hkMotion::MOTION_BOX_INERTIA, HK_COLLIDABLE_QUALITY_MOVING },
    };

    class cProp : public PHYSICS::cNetDynamicBody, public ExplosionManager::cExplosionCallback,
        public AI::cDynamicObstacleOwner, public Equip::cSatchelChargeTarget
    {
    public:
        // CD2 0x827293E0: placement factory.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x82729410 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcPropClass;
        // RuffKing's name (protected there); CD2's is at 0x8384AC00.
        static Fun_Runtime::cRandGen ms_Randomiser;
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2's prop script-host slot holds 0x8245AE28, rather than
        // cDynamicBody's 0x82684BC0 (including the traffic-light table).
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x82729538, called by cTrafficLight's destructor (0x827475C8).
        cProp(GOM::cObjectPrototype *); // CD2 0x82337808
        virtual ~cProp();
        virtual Fun_Runtime::RetVal Term(); // CD2 0x822C5828
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // CD2 0x827296C0, primary slot 18
        virtual void NotifyDetonation(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char);
        virtual void CreateDynamicObstacle();
        virtual void ActivateDynamicObstacle();
        virtual unsigned char GetDynamicObstacleInput();
        virtual const char *RetClassName() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2's cProp table 0x8200DFC8 has 341 primary slots, extending cNetDynamicBody's 314.
        // These slot indices are retained until the individual virtual names/signatures are recovered.
        // Slot 316 is RuffKing's ForceSetVelocity(Fun_Runtime::OldVec3); CD2 0x82729C58 builds a vector and calls
        // the body's velocity setter (slot 109). CD2's RegisterMethods (0x827294A8) registers it as "SetVelocity".
        virtual void Breakoff(bool bForce); virtual void vf315(); virtual void ForceSetVelocity(Fun_Runtime::OldVec3 v); virtual void OnSpawnedAsFragment(cGameBase *pParent); virtual void vf318();
        virtual void vf319(); virtual void vf320(); virtual void ResetHavokPhysics(); virtual void vf322(); virtual void vf323();
        virtual void vf324(); virtual void vf325(); virtual void TurnOffLights(); virtual void vf327(); virtual void vf328();
        // Slot 321 is RuffKing's ResetHavokPhysics (CD2 0x8272AC60).
        // Slot 326 is RuffKing's TurnOffLights: CD2 0x8272B0D0 switches off the prop's lights and its spawn point's.
        // Slot 332 (CD2 0x827303E8) takes a node ID: it sends the network event cVehicle's vf381 sends, with 4 in
        // place of its 3, for a valid node of an object with an ID.
        virtual void vf329(); virtual bool vf330(); virtual void vf331(); virtual void vf332(unsigned char nNodeID); virtual void vf333();
        virtual void vf334(); virtual unsigned int RetInteractionAnimID() const; virtual void vf336(); virtual void vf337(); virtual void vf338();
        virtual void vf339(); virtual void vf340();
        class cPropPrototype : public PHYSICS::cDynamicBody::cDynamicBodyPrototype
        {
        public:
            // RuffKing's first own field; CD2's cSpinningProp::GoToInitialState (0x8273EC48) compares it with eMT_DYNAMIC.
            eMotionType m_nMotionType;                      // 0x280
            // RuffKing's attached-VFX data, 0x60 bytes each. CD2's SpawnAttachedVFX (0x82729D80) reads
            // m_nAttachedVFXId at +0x50 and m_bRandSpawn at +0x57 of each entry at +0x2A0.
            struct tAttachedVFXData
            {
                Fun_Runtime::Mtx m_RelativeMtx;                 // 0x00
                float m_fRandRespawnTimeMin;                    // 0x40
                float m_fRandRespawnTimeMax;                    // 0x44
                float m_fRandLifetimeMin;                       // 0x48
                float m_fRandLifetimeMax;                       // 0x4C
                int m_nAttachedVFXId;                           // 0x50
                unsigned char m_nTurnOffFlags;                  // 0x54
                bool m_bUseParentOrientation;                   // 0x55
                bool m_bUseOffset;                              // 0x56
                bool m_bRandSpawn;                              // 0x57

                CD2_LAYOUT_CHECKS(tAttachedVFXData,
                    CD2_SIZE(tAttachedVFXData, 0x60)
                    CD2_OFFSET(tAttachedVFXData, m_nAttachedVFXId, 0x50)
                    CD2_OFFSET(tAttachedVFXData, m_bRandSpawn, 0x57))
            };
        private:
            unsigned char m_unmodelled284[0x2A0 - 0x284];
        public:
            tAttachedVFXData m_AttachedVFXData[2];          // 0x2A0
        private:
            // RuffKing's name; CD2's SpawnH2HVFX (0x8272C490) attaches this effect.
            friend class cProp;
            int m_nH2HVFXId;                                // 0x360
            unsigned char m_unmodelled364[0x368 - 0x364];
            // RuffKing's attached-light data; CD2's InitAttachedLights (0x8272C058) reads the light type of each entry.
            struct tAttachedLightData
            {
                short nLightType;                               // 0x0
                const GameRenderer::cNodeInfo *pLightNodeInfo;  // 0x4
                float fDamageRangeSq;                           // 0x8
            };
            tAttachedLightData m_AttachedLightData[5];      // 0x368
            unsigned char m_unmodelled3A4[0x458 - 0x3A4];
        public:
            // RuffKing's name and offset; cProp's AllowDeath (0x8272C2F8) tests it.
            bool m_bCanBreakApart;                          // 0x458
        private:
            unsigned char m_unmodelled459[0x45A - 0x459];
        public:
            // RuffKing's name and offset; cProp's ShouldHaveObjectPathPhantom (0x8272AA00) tests it.
            bool m_bHasPathPhantom;                         // 0x45A
        private:
            unsigned char m_unmodelled45B;
        public:
            // RuffKing's name; ApplyBlastDamageEffect (0x8272B338) tests it before it sets the prop on fire.
            bool m_bCanBeOnFire;                            // 0x45C
        private:
            unsigned char m_unmodelled45D;
        public:
            // RuffKing's name and offset; CD2's SetExplosive (0x8272BE98) passes it to cExplosive::Init.
            unsigned char m_nExplosionLevel;                // 0x45E
        private:
            unsigned char m_unmodelled45F[0x47A - 0x45F];
        public:
            // RuffKing's name and offset; DoDynamicPropCoverInvalidation tests it.
            bool m_bCanAffectCover;                         // 0x47A
        private:
            unsigned char m_unmodelled47B[0x4F0 - 0x47B];

        public:
            cPropPrototype(const RWS::CAttributePacket &);   // 0x8272D390
            // Reference override; CD2 prototype slot 5 at 0x8272F190 returns Ret_OK.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            // CD2 0x8272D688, called by derived prototype attribute handlers.
            virtual void HandleAttributes(const RWS::CAttributePacket &);

            CD2_LAYOUT_CHECKS(cPropPrototype,
                CD2_SIZE(cPropPrototype, 0x4F0)
                CD2_OFFSET(cPropPrototype, m_nMotionType, 0x280)
                CD2_OFFSET(cPropPrototype, m_nH2HVFXId, 0x360)
                CD2_OFFSET(cPropPrototype, m_AttachedLightData, 0x368)
                CD2_OFFSET(cPropPrototype, m_bCanBreakApart, 0x458)
                CD2_OFFSET(cPropPrototype, m_bHasPathPhantom, 0x45A)
                CD2_OFFSET(cPropPrototype, m_nExplosionLevel, 0x45E)
                CD2_OFFSET(cPropPrototype, m_bCanAffectCover, 0x47A))
        };
        // RuffKing's inline (its out-of-line copy 0x822E12E0).
        cPropPrototype *RetPropPrototype() { return static_cast<cPropPrototype *>(m_pPrototype); }
        // Reference name; CD2 broken-state callbacks call 0x8272AFE0 with eMT_DYNAMIC.
        void SetMotion(eMotionType);
        // Descriptive name ours; CD2 0x8272BE98 creates the prop's explosive from the prototype level,
        // or returns it to the explosion manager when false.
        void SetExplosive(bool bSet);
        // RuffKing's; CD2 0x8272D2C0 detonates the explosive, or only stops it being live on a proxy.
        void Detonate(bool bInstant);
        // RuffKing's; CD2 0x8272C058 takes a pool light for each _PROPLIGHT_ frame of the clump.
        void InitAttachedLights();
        // RuffKing's; CD2 0x8272C490 attaches the prototype's hand-to-hand effect to its frame.
        void SpawnH2HVFX();
        // RuffKing's; CD2 0x822C33E8.
        bool AttachVFX(unsigned int nEffectID, tAttachedEffectParams &Params, tAttachedVFXHandle *pHandle);
        // RuffKing's; CD2 0x82729B58 handles another node's termination of a prop.
        static void ProcessTermMsg(unsigned int nID, unsigned int nNodeID, bool bForceDelete);
        // RuffKing's name; CD2 0x8272BF48 returns whether the prop holds a live, attached explosive.
        bool CanExplode();
        // RuffKing's (out of line there): CD2 expands it into TurnOffLights and SetAttachedVFXAlpha, which test the
        // pointer as a materialised bool. The two returns keep that test; `return m_pGlobalLightSpawnPoint != 0;` folds.
        bool IsGlobalLightProp() const
        {
            if (m_pGlobalLightSpawnPoint)
                return true;
            return false;
        }
        // Descriptive name ours: CD2's cAUMission::OnMissionCriticalPropDetached (0x8245E4B0) reads the member directly
        // at +0xA2C; this inline accessor compiles to the same load.
        eMotionType RetMotionType() const { return m_nMotionType; }
    protected:
        // RuffKing's (out of line there); CD2 inlines it into the net-role overrides (0x827296A0).
        void DoDynamicPropCoverInvalidation()
        {
            if (RetPropPrototype()->m_bCanAffectCover)
                AI::cCoverPoint::SetPropCoverValidity(this, false);
        }
    public:

    private:
        unsigned char m_unknown7B4[0x7B8 - 0x7B4];
        // RuffKing's names and types, 0x28..0x70 below RuffKing's offsets; the destructor (0x82729538) destroys them.
    public:
        // Public in RuffKing; cSlidingDoor's OnFinishedSlidingToMin (0x82746D60) plays a one-shot on it.
        Audio::cPhysicsBodyGameObject m_PropAudio;              // 0x7B8
    private:
        cPropDamageManager m_PropDamageManager;                 // 0x880
    protected:
        // RuffKing's access (protected).
        cPropCollisionManager m_ColDamageListener;              // 0xA24
        // RuffKing's order; CD2 0x82730450 tests the explosive pointer at +0xA30.
        eMotionType m_nMotionType;
        ExplosionManager::cExplosive *m_pExplosive;
    private:
        unsigned char m_unknownA34[0xA94 - 0xA34];
        // RuffKing's name; ApplyBlastDamageEffect (0x8272B338) clears it after the first explosive blast.
        bool m_bInitialExplosionImpulse;                // 0xA94
        // CD2 RetName (0x8272C3E0) returns this+0xA79 through the +0x1C cScriptHost subobject (complete
        // offset 0xA95). RuffKing's cProp has no name field there; the extent is unknown, only the start.
        // RuffKing's 8-byte m_pTargetFrame follows the name; OnSpawnedAsFragment (0x8272AA20) stores the null frame
        // {0, 0xFF} to 0xAC8, which bounds the name.
        char m_szName[0xAC8 - 0xA95];
        cFrame m_pTargetFrame;                          // 0xAC8 (RuffKing's name and 8-byte type)
        // SetAttachedVFXAlpha (0x82729F20) and TurnOffLights (0x8272B0D0) iterate five lights here and call
        // SetAlphaPercent/SetMode.
        VFX::cGlobalLight *m_apAttachedLights[5];        // 0xAD0
        // RuffKing's name and type; TurnOffLights reaches its two lights at +0x70, and Init (0x827296C0) zeroes it.
        Activity::cGlobalLightPropSpawnPoint *m_pGlobalLightSpawnPoint; // 0xAE4
        unsigned char m_unknownAE8[0xAEF - 0xAE8];
        // RuffKing's HUD flags and order; OnSpawnedAsFragment (0x8272AA20) clears the first three.
        bool m_bHudExplosive;                           // 0xAEF
        bool m_bHudDestructible;                        // 0xAF0
        // Descriptive name ours: CD2's Slot13 (0x82729CA8) sets it when it adds the prop's equipment marker to the map;
        // LeavePhysicalState (0x8272A370), OnSpawnedAsFragment (0x8272AA20) and vf338 (0x8272B150) clear it before
        // RemoveMarker(eMarkerType_Equipment, this).
        bool m_bRegisteredObjectType;                   // 0xAF1
        bool m_bMissionCritical;                        // 0xAF2
        // RuffKing's name; OnSpawnedAsFragment (0x8272AA20) calls Ext_8236AB10 when set.
        bool m_bRegisteredWithHUD;                      // 0xAF3
        unsigned char m_unknownAF4[0xB00 - 0xAF4];
        // Reference array, 0x70 bytes below RuffKing's +0xB70 in CD2.
        tAttachedEffect m_vAttachedEffects[6];
        // Reference order; CD2 constructor 0x82337808 initializes these pointer,
        // handle and frame members and the two point interfaces at +0xDC8/+0xDE8.
        VFX::cParticleEffectInstance *m_pBreakOffVFX;
        VFX::cParticleEffectInstance *m_pDestroyedVFX;
        tAttachedVFXHandle m_FireVFXHandle;
        tAttachedVFXHandle m_RocketTrailVFXHandle;
        tAttachedVFXHandle m_H2HVFXHandle;
        cFrame m_H2HPointFrame;
        tAttachedVFXPoint m_aVFXPointHandle[2];
        // Reference name/type; CD2 water callbacks 0x8272C400/0x8272C448
        // set/clear bit 1 here, 0x70 bytes below RuffKing's +0xE78.
        unsigned char m_nTurnOffVFXFlags;
        unsigned char m_unknownE09[0xE1C - 0xE09];
        // RuffKing's name; CD2's CheckForReplicationActivation (0x8272A650) tests this byte, and the
        // following m_pCarrierObj is 0x70 below RuffKing's, matching the field's shift.
        bool m_bAllowNetworking;                                // 0xE1C
        unsigned char m_unknownE1D[0xE20 - 0xE1D];
        Fun_Runtime::cSafeDeletablePointer<Vehicle::cHelicopter> m_pCarrierObj;  // 0xE20

    protected:
        virtual void UpdateRenderMatrix();   // overrides cNonGameBase's slot 26; 0x826DA5B8 (folded with cVehicle's)

        // CD2: cProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool EnterPhysicalState(); // 7: 0x8273B110
        virtual void LeavePhysicalState(); // 27: 0x8272A370
        virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity); // 61: 0x8272C3E8
        virtual bool IsManagedByActivityManager(); // 62: 0x823B8858
        virtual void vf68(); // 68: 0x8272BFA0
        virtual void vf72(); // 72: 0x826D0C18
        virtual void GetLocalAABB(Fun_Runtime::tAABB &OABB) const; // 103: 0x8272CCD8
        virtual void GetWorldAABB(Fun_Runtime::tAABB &AABB) const; // 104: 0x8272D218
        virtual void GetAILocalAABB(Fun_Runtime::tAABB &OABB); // 105: 0x8272CD70
        virtual void GetAICenterPosition(Fun_Runtime::Vec3 *pCenter); // 106: 0x8272D168
        virtual bool ShouldDisplayHealthBar(); // 129: 0x8272C2F8
        virtual float RetHardLockTargetDelay() const; // 132: 0x8272D2B0
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x82729F20
        virtual hkCollidableQualityType RetCollidableQuality(hkMotion::MotionType); // 156: 0x8272F1A0
        virtual void GetLocalAABB(hkAabb *) const; // 174: 0x8272CA50
        virtual void GetWorldAABB(hkAabb *) const; // 175: 0x8272CB28
        virtual void GetAILocalAABB(hkAabb *pAABBox); // 176: 0x8272CE68
        virtual void GetAIWorldAABB(hkAabb *); // 177: 0x8272CF20
        virtual bool RetUseAlternateAvoidanceAABB(); // 179: 0x82457A68
        // Reference name: OnApproachedByLocalPlayer; inherited placeholder retained.
        // Inline in CD2's turret callback (0x8274BB58).
        virtual void OnApproachedByLocalPlayer() // 226: 0x82730450
        {
            if (m_pExplosive)
                Trigger::cTriggerManager::Instance().NotifyEvent(Trigger::eTriggerEvent_PlayerApproachedExplosiveObject);
        }
        // CD2 cProp table 0x8200DFC8 overrides cNetDynamicBody's empty slots.
        virtual void ImpactAudio(float fDeltaVelocity); // 258: 0x82730470
        virtual void ScrapeAudio(float fRelativeVelocity); // 259: 0x82730488
        virtual void PickUpAudio(); // 260: 0x827304A0
        virtual void WaterEntryAudio(float); // 261: 0x82258750
        virtual void WaterExitAudio(float); // 262: 0x827304B8
        virtual void EnterGhostState(); // 271: 0x8272AAC8
        virtual bool CanBeCarriedBy(CHARACTER::cCharacter *pCharacter); // 283: 0x823A22E0
        virtual void OnEnterNetRoleAuthority(etNetRole); // cNetRoleObject 2: 0x827296A0
        virtual void OnEnterNetRoleSimulated(etNetRole); // cNetRoleObject 3: 0x827296A0
        virtual void SetPingedFieldStatesForNode(unsigned char); // cReplicatedClass 20: 0x827303C0
        virtual char const * RetName() const; // cSafeDeletable 4: 0x8272C3E0
    protected:
        // CD2: cProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        // CD2 table 0x8200DFC8 owns these entries; cNetDynamicBody retains the body defaults at them.
        virtual void ApplyFirearmsDamageEffect(Damage::cDamage &); // 86: 0x8272B1F0
        virtual void ApplyFightingDamageEffect(Damage::cDamage &); // 87: 0x8272B2B0
        virtual void ApplyUVLightDamageEffect(Damage::cDamage &); // 91: 0x8272B540
        virtual void ApplyBlastDamageEffect(Damage::cDamage &, bool); // 92: 0x8272B338
        virtual GOM::cPointOfInterest *RetPointOfInterest(int nPoint); // 122: 0x82457A50
        virtual unsigned char RetNumPointsOfInterest(); // 123: 0x8288FB78
        // CD2 table 0x8200DFC8 overrides these cNetDynamicBody/cDynamicBody slots.
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint); // 158: 0x8272ADB0
        virtual void TriggerEnterWater(float fWaterLevel); // 284: 0x8272C400
        virtual void TriggerExitWater(float fWaterLevel); // 285: 0x8272C448
        // Reference name/signature; CD2 0x8272C5A0 releases attached effects
        // whose turn-off flags overlap this mask.
        void UnAttachEffects(unsigned char nTurnOffFlags);
        // Inline in CD2: EventTriggerEndFire (0x8272B858) expands this scan twice.
        void UnAttachEffect(tAttachedVFXHandle *pHandle)
        {
            if (pHandle->m_pAttachedEffect)
            {
                for (int i = 0; i < 6; ++i)
                {
                    if (pHandle->m_pAttachedEffect->m_pInstance == m_vAttachedEffects[i].m_pInstance)
                    {
                        m_vAttachedEffects[i].Release();
                        break;
                    }
                }
            }
        }
        virtual void SetUpPointsOfInterest(); // 127: 0x8272BC10
        virtual void CreateHavokPhysics(); // 153: 0x8272ABE0
        virtual void DeleteHavokPhysics(); // 154: 0x8272AC18
        virtual void CalculateRelevancy(int); // cReplicatedClass 2: 0x827302C0
        virtual void CalculateLOD(int); // cReplicatedClass 3: 0x822D76B0
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x8272F450
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x8272F878
        virtual void ReplicateHeaderData(); // cReplicatedClass 10: 0x8272F1E0
        virtual unsigned int GetNumObjectIDBits() const; // cReplicatedClass 16: 0x82882258
        // CD2 table 0x8200DFC8 and its secondaries also differ from cNetDynamicBody's (0x82131E80) at these slots
        // (cNetDynamicBody leaves IsSequential and IsOwnedLocally pure).
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x82729CA8
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x8272C228
        virtual void TickUpdate(float fDeltaTime); // 23: 0x822C2DF0
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x8272A7F8
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x8237D638
        virtual bool LocateCollisionModel(PHYSICS::cBodyCinfo *pConstructInfo, PHYSICS::cColData *pData); // 217: 0x82604F40
        virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying); // 254: 0x8272AB30
        virtual cFrame RetStartFrame(GameRenderer::cLODClump &pClump); // 266: 0x821D1C58
        // The explosive's IsInDangerZone test against the prop's own position (cVehicle's copy is 0x826DA608).
        virtual bool vf280(const Fun_Runtime::Vec3 &vecPos); // 280: 0x8272C370
        virtual void vf281(); // 281: 0x8221A208
        virtual void vf282(); // 282: 0x82457A88
        // RuffKing's name; CD2 0x8272A650 tests m_bAllowNetworking and vf330.
        bool CheckForReplicationActivation();
        virtual bool ShouldHaveObjectPathPhantom(); // 288: 0x8272AA00
        virtual void SpawnAttachedVFX(); // 295: 0x82729D80
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x82729DE0
        virtual bool IsA(const Fun_Runtime::cClass &) const; // cRegisteredClass 1: 0x82729318
        virtual bool IsSequential() const; // cReplicatedClass 6: 0x827E56A8
        virtual bool IsOwnedLocally(); // cReplicatedClass 14: 0x82537F88
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const; // cReplicatedClass 22: 0x82889A60
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x8288D5C0
        virtual cGameBase *RetSatchelAttachObject(); // cSatchelChargeTarget 2: 0x826AB168
        virtual void OnAttachSatchelCharge(Equip::cCWSatchelCharge *); // cSatchelChargeTarget 5: 0x826CE5C8
        virtual void OnDetachSatchelCharge(Equip::cCWSatchelCharge *); // cSatchelChargeTarget 6: 0x8272AB60
    protected:
        virtual void EventTriggerStartFire(CHARACTER::cCharacter *); // cIgnitable 10: 0x8272B5E8
        virtual void EventTriggerEndFire(); // cIgnitable 12: 0x8272B858
    protected:
        CD2_LAYOUT_CHECKS(cProp,
            CD2_SIZE(cProp, 0xE30)
            CD2_OFFSET(cProp, m_PropAudio, 0x7B8)
            CD2_OFFSET(cProp, m_PropDamageManager, 0x880)
            CD2_OFFSET(cProp, m_ColDamageListener, 0xA24)
            CD2_OFFSET(cProp, m_nMotionType, 0xA2C)
            CD2_OFFSET(cProp, m_pExplosive, 0xA30)
            CD2_OFFSET(cProp, m_pTargetFrame, 0xAC8)
            CD2_OFFSET(cProp, m_apAttachedLights, 0xAD0)
            CD2_OFFSET(cProp, m_pGlobalLightSpawnPoint, 0xAE4)
            CD2_OFFSET(cProp, m_bHudExplosive, 0xAEF)
            CD2_OFFSET(cProp, m_bHudDestructible, 0xAF0)
            CD2_OFFSET(cProp, m_bRegisteredObjectType, 0xAF1)
            CD2_OFFSET(cProp, m_bMissionCritical, 0xAF2)
            CD2_OFFSET(cProp, m_bRegisteredWithHUD, 0xAF3)
            CD2_OFFSET(cProp, m_vAttachedEffects, 0xB00)
            CD2_OFFSET(cProp, m_pBreakOffVFX, 0xDA0)
            CD2_OFFSET(cProp, m_pDestroyedVFX, 0xDA4)
            CD2_OFFSET(cProp, m_FireVFXHandle, 0xDA8)
            CD2_OFFSET(cProp, m_RocketTrailVFXHandle, 0xDB0)
            CD2_OFFSET(cProp, m_H2HVFXHandle, 0xDB8)
            CD2_OFFSET(cProp, m_H2HPointFrame, 0xDC0)
            CD2_OFFSET(cProp, m_aVFXPointHandle, 0xDC8)
            CD2_OFFSET(cProp, m_nTurnOffVFXFlags, 0xE08)
            CD2_OFFSET(cProp, m_bAllowNetworking, 0xE1C)
            CD2_OFFSET(cProp, m_pCarrierObj, 0xE20))

    public:
        // CD2 table 0x8200DFC8 differs from cNetDynamicBody at these inherited slots.
        virtual void EndInterpolationOptional(); // slot 304: 0x82457AB8
        virtual void SetDeletingReason(char); // slot 309: 0x82457AC8
        virtual char GetDeletingReason(); // slot 310: 0x82457AD0
    };

    // RuffKing's name (a global function there, with two more parameters that ask the owner for the prop); CD2
    // 0x82730510: the prop that has the network ID, or null.
    cProp *GetPropDirectFromID(unsigned int nID);

    inline bool cPropDamageManager::HasFragmentableParts()
    {
        return m_pProp->RetPropPrototype()->m_bCanBreakApart && m_FragmentManager.HasFragmentableParts();
    }
}

#endif // PROP_CPROP_H
