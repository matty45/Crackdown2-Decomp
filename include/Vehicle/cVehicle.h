// Vehicle::cVehicle (Crackdown 2): the base of every vehicle. Bases from RuffKing, confirmed by CD2's constructor
// (0x826CCD70) and destructor (0x826CE0E8), which call cNetDynamicBody's (0x82687ED0, 0x82687FE8) and install the same
// subobject tables as cProp: cNetDynamicBody's at 0..0x510, cExplosionCallback at 0x7A0, cDynamicObstacleOwner at 0x7A4
// and cSatchelChargeTarget at 0x7AC. Size 0x1740 (StaticCreateClass, registrar). Primary table 0x82015B40: 442 slots,
// 314..441 added here.
//
// Own virtuals: names are given only where the slot's body lines up with RuffKing's declaration order. CD2 slots 354..360
// match RuffKing's RetRoofCover..RetTheoreticalMaxMPH (three float getters, IsAgencyVehicle returning false at 356,
// IsApproxStationary calling the speed virtual at 357); 399..429 match RetNumberOfOccupants..HandleTryToEnterInteract-
// PermissionQuery (422, the four-argument IsNearTurret, calls 421 with the prototype's tolerances). The other slots keep
// their index as a placeholder name until their bodies are identified.
//
// Instance fields: only those a matched function uses are declared; the rest is unmodelled storage. Members the
// constructor and destructor reveal, in RuffKing's order (RuffKing names, CD2 offsets): m_VehicleAudio 0x7D0,
// m_Msg_Data_Modified 0x8F4, m_apComponentFrames[122] 0x8FC (8-byte frames), m_pVehicleController 0xD08, an object
// with its own destructor at 0xD5C, m_pExplosionInstigator 0x10E0, m_pExplosionAttacker 0x10F0, a listener at 0x1108,
// m_Msg_Vehicle_Controls 0x1128, m_VehicleSeats 0x1180, m_VehicleSeatData[6] 0x11B0 (0x5C bytes each),
// m_VehicleTurrets 0x1410 and a string at 0x15C4 that RuffKing does not have.
#ifndef VEHICLE_CVEHICLE_H
#define VEHICLE_CVEHICLE_H

#include "rws/attributes.h"
#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
#include "PHYSICS/cNetDynamicBody.h"
#include "ExplosionManager/cExplosionCallback.h"
#include "AI/cDynamicObstacleOwner.h"
#include "Equip/cSatchelChargeTarget.h"
#include "fun_runtime/vectorip.h"
#include "fun_runtime/stringc.h"
#include "fun_runtime/string.h"
#include "Vehicle/cVehicleTurret.h"
#include "VFX/cGlobalLightManager.h"
#include "PHYSICS/cBuoyancyAction.h"
#include "PHYSICS/cVehicleControls.h"
#include "Audio/cPhysicsBodyGameObject.h"
#include "Damage/cVehicleDamageManager.h"
#include "Damage/cCollisionDamageListener.h"
#include "Vehicle/cVehicleSeat.h"
#include "fun_runtime/safedeletablepointer.h"
#include "rws/eventid.h"
#include "rws/msg.h"

namespace VFX { class cGlobalLight; class cParticleEffectInstance; }
namespace PHYSICS { class cDynamicBodyInteractionData; }
namespace VEHICLE_CONTROL { class cVehicleController; }
namespace CHARACTER { class cCharacterInterface; }
namespace ExplosionManager { class cExplosive; }

namespace Vehicle
{
    class cVehicleSeat;
    class cVehicle;

    // CD2 0x826DA7C0: cVehicle's out-of-line post-spawn/physics helper; unscaffolded, address name ours.
    void Ext_826DA7C0(cVehicle *pVehicle);
    // CD2 0x825FC7A8: cDamageMorphManager's out-of-line reset; unscaffolded, address name ours.
    void Ext_825FC7A8(Damage::cDamageMorphManager *pManager);
    // CD2 0x822F0668: the network-mode predicate vf430 tests; unscaffolded, address name ours.
    bool Ext_822F0668();
    // CD2 0x82296A48: the shared component-frame setup every class's slot-14 body calls (cDynamicBody's
    // slot 14 at 0x82685850 is a one-line call to it); unscaffolded, address name ours.
    void Ext_82296A48(cGameBase *pObject, GameRenderer::cLODClump *pClump);
    // CD2 0x82BD1588: Havok helper linking a rigid body to a collision listener; cTransformingCar::vf16 calls it.
    void Ext_82BD1588(hkRigidBody *pBody, Damage::cCollisionDamageListener *pListener);

    // CD2 0x826DD928, name ours: the vehicle with that network ID.
    void *RetObjectFromID(unsigned int nUniqueID);

    // The name is ours: CD2 0x8373BB18, which cVehicle::RetHardLockTargetDelay (0x826DAA30) returns.
    extern float g_fVehicleHardLockTargetDelay;

    // CD2 0x8377AC80: the four {health threshold, effect id} entries SetupInitiallyDamaged scans (UpdateVFXDamage
    // reads the same table). Unscaffolded global; the address-derived name and the entry layout are ours.
    struct tVehicleDamageThreshold
    {
        float m_fHealth;
        int m_nEffectId;
    };
    extern tVehicleDamageThreshold g_8377AC80[4];

    // RuffKing's vehicle kinds (its PDB values); cLandVehicle's FullySubmergedEvent (0x826C30B0) keeps the engine of
    // eVT_SUV running.
    enum eVehicleType
    {
        eVT_CAR = 0,
        eVT_VAN,
        eVT_SUV,
        eVT_TRUCK,
        eVT_BOAT,
        eVT_APC,
        eVT_BIKE,
    };

    // RuffKing's engine states; CD2's StartEngine stores 1 and StopEngine tests 1 and 2 before storing 3.
    enum etEngineStatus
    {
        eENG_OFF = 0,
        eENG_STARTING,
        eENG_RUNNING,
        eENG_STOPPING,
        eENG_BROKEN,
    };

    // RuffKing's light kinds; cLandVehicle's TurnOnVehicleLights (0x826C5268) passes 0, 1 and 2 for its large and
    // small headlights and tail lights, as RuffKing's does.
    enum eVehicleLightType
    {
        eVLT_Headlight_Large = 0,
        eVLT_Headlight_Small,
        eVLT_TailLight,
        eVLT_BreakLight,
        eVLT_ReverseLight,
        eVLT_PoliceLightRed,
        eVLT_PoliceLightBlue,
        eVLT_ConstructionLight,
        eVLT_SpotLight,
        eVLT_WarningLight,
        eVLT_Max,
    };

    class cVehicle : public PHYSICS::cNetDynamicBody, public ExplosionManager::cExplosionCallback,
        public AI::cDynamicObstacleOwner, public Equip::cSatchelChargeTarget
    {
    public:
        // Name, base and size (0x350, as RuffKing's static_assert) from RuffKing; CD2's MakeNew (0x826CC708) allocates
        // 0x350 bytes. Its constructor (0x826D95B8) initializes RuffKing's fields at their offsets from m_sProfileName
        // (0x280) to m_nColourCycleMax (0x318); from there CD2 has one more word, so m_strAudioVehicleType is at 0x334.
        // Only the fields a matched function uses are declared; the destructor (0x826D9730) destroys the three strings.
        class cVehiclePrototype : public PHYSICS::cDynamicBody::cDynamicBodyPrototype
        {
        public:
            cVehiclePrototype(const RWS::CAttributePacket &);   // CD2 0x826D95B8
            virtual ~cVehiclePrototype();                       // CD2 0x826D9730 (derived deleting destructors call it)

        private:
            // RuffKing's names and types.
            Fun_Runtime::cString m_sProfileName;            // 0x280
            Fun_Runtime::cString m_sDamageProfileName;      // 0x29C
        public:
            eVehicleType m_eVehicleType;                    // 0x2B8 (RuffKing's name and offset)
        private:
            unsigned char m_unmodelled2BC[0x2C4 - 0x2BC];
        public:
            // RuffKing names and offsets; CD2's IsNearTurret (0x826D79B8) passes them.
            float m_VehicleSeatEntranceAngle;               // 0x2C4
            float m_VehicleSeatEntranceXZDistTolerance;     // 0x2C8
        private:
            unsigned char m_unmodelled2CC[0x2FC - 0x2CC];
        public:
            // RuffKing's name and offset; cVehicle::CreateObjectPathPhantom (0x826D9408) passes it as the volume.
            float m_fVehicleSoundVolume;                    // 0x2FC
        private:
            unsigned char m_unmodelled300[0x334 - 0x300];
            Fun_Runtime::cStringc m_strAudioVehicleType;    // 0x334 (RuffKing's name)

            // CD2: cVehiclePrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x826D97E0
            virtual Fun_Runtime::RetVal Init(RWS::CAttributePacket const &); // 5: 0x823BE588
        private:
            CD2_LAYOUT_CHECKS(cVehiclePrototype,
                CD2_SIZE(cVehiclePrototype, 0x350)
                CD2_OFFSET(cVehiclePrototype, m_sProfileName, 0x280)
                CD2_OFFSET(cVehiclePrototype, m_sDamageProfileName, 0x29C)
                CD2_OFFSET(cVehiclePrototype, m_fVehicleSoundVolume, 0x2FC)
                CD2_OFFSET(cVehiclePrototype, m_strAudioVehicleType, 0x334)
                CD2_OFFSET(cVehiclePrototype, m_eVehicleType, 0x2B8)
                CD2_OFFSET(cVehiclePrototype, m_VehicleSeatEntranceAngle, 0x2C4)
                CD2_OFFSET(cVehiclePrototype, m_VehicleSeatEntranceXZDistTolerance, 0x2C8))
        };

        // CD2 placement factory 0x826CC770 forwards only this.
        cVehicle();                     // CD2 0x826CCD70
        virtual ~cVehicle();            // CD2 0x826CE0E8
        // Registered-class table 0x82135414: slot 0 (0x826CC6F8).
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x826CC760: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826D2AB8: detach an instance from the ten-record attached-VFX list and release it. Name ours.
        void ReleaseAttachedVFXInstance(VFX::cParticleEffectInstance **ppInstance);
        // CD2 0x826D2FE8: find the record holding ppInstance, set its value and flags, and optionally release it.
        // CD2's body never reads the third argument (it arrives in r5); its twelve callers pass a per-call value there,
        // so it is left unnamed. The descriptive name is ours.
        void SetAttachedVFXInstance(VFX::cParticleEffectInstance **ppInstance, float fValue, bool, bool bRelease);
        // CD2 spawning initializer 0x82FE9A28 names placement factory 0x826cc770.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x826CC860 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcVehicleClass;
        // CD2 0x826CC708, registered by the class-factory registrar (0x82FE99D8).
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x826CC798, registered as the script method "SetIsBeingHiJackedByAI".
        void SetIsBeingHiJackedByAI(bool bHiJacked);
        // CD2 script method; its out-of-line copy is 0x823EBDF8.
        bool RetIsBeingHiJackedByAI() { return m_bIsBeingHiJackedByAI; }

        // CD2 slot 197 reads the reference-named 16-bit collision-system group.
        virtual unsigned short RetCollisionSystemGroup();
        // CD2 script method 0x826D5008; counts the inline pointer vector.
        int RetNumberOfSeats();
        // RuffKing's inline count; CD2's RetPtrPassenger (0x826D4FC8) compares it signed.
        int RetNumberofVehicleSeats() const { return m_VehicleSeats.size(); }
        // RuffKing's (out of line there); CD2 expands it in RetSwapSeat (0x826D6F48, twice) and in
        // HandleTryToCloseAlterantiveDoorPermissionQuery (0x826DEA30). Both compute the vector's address before they read
        // its end: the count is taken through a reference (a count of the member itself reads the end at its offset).
        cVehicleSeat *RetVehicleSeat(int nSeat)
        {
            const Fun_Runtime::cVectorip<cVehicleSeat *, 6> &seats = m_VehicleSeats;
            if (nSeat < 0 || static_cast<int>(seats.size()) <= nSeat)
                return 0;
            return m_VehicleSeats[nSeat];
        }
        // RuffKing's inline (its out-of-line copy 0x822D3850 tests the seat vector for empty, then returns the first
        // seat's occupant); CD2 expands it in cAgencySquadChopper::HandleEvents (0x826EFC90).
        CHARACTER::cCharacterInterface *RetDriver()
        {
            if (m_VehicleSeats.empty())
                return 0;
            return m_VehicleSeats[0]->RetOccupant();
        }
        // RuffKing's; CD2 0x826D6F48.
        unsigned int RetSwapSeat(unsigned int nSeat);
        // CD2 script methods "RetPtrPassenger" (0x826D4FC8; RuffKing's RetPassenger) and "IsSeatOccupied" (0x826D6940).
        CHARACTER::cCharacterInterface *RetPtrPassenger(int nSeat);
        // RuffKing's name and signature; a CD2 script method (0x823A1928, in the order-list region).
        Fun_Runtime::Vec3 RetGetClearPosition(Fun_Runtime::OldVec3 vPosition, float fRadius);
        bool IsSeatOccupied(unsigned int nSeat);
        // CD2 0x826D6990 (11 callers) is RuffKing's IsSeatOccupied body (seat index from 0, same signature); CD2's
        // script registration gives that name to the 1-based form above, so this name is ours.
        bool IsSeatIndexOccupied(unsigned int nSeat);
        // RuffKing's name; CD2 0x826D9450 is whether the first seat's occupant is a player character.
        bool IsPlayerDriver();
        // RuffKing's name; CD2 0x826D94F8 returns whether any seat's occupant is the local player character.
        bool IsPlayerInVehicle();
        // RuffKing's; CD2 0x826D6B98 (HandleTryToCloseDoorInteractionPermissionQuery calls it first, as RuffKing's).
        bool CanSeatDoorBeClosed(unsigned int nSeat);
        // CD2 0x826D6ED0 (3 callers): remove the motor from the door at a seat. The name is ours.
        void RemoveSeatDoorMotor(unsigned int nSeat);
        // RuffKing's name; CD2 0x826D6E40 opens the door at a seat to the given fraction.
        void OpenSeatDoor(unsigned int nSeat, float fOpenFraction);
        // CD2 script method "Detonate" (0x826D93D0) tail-calls BlowUp (0x823169C8) with RuffKing's argument order.
        void Detonate(CHARACTER::cCharacterInterface *pAttacker);
        // RuffKing's name and parameter name (CD2 0x826D51B0): whether pObject occupies one of the seats.
        // RetCollisionLayer (0x826D4DB0) passes the local player object itself.
        bool IsInVehicle(cNonGameBase *pObject);
        // RuffKing's; CD2 0x826D5020 returns the turret slot only while it holds a turret.
        cVehicleTurret *RetVehicleTurret(int nTurret);
        // RuffKing's (out of line there); CD2 expands it (cChaseBehaviour::EnterDriveFleeing, 0x824CEB38). Defined
        // after cVehicleController (VEHICLE_CONTROL/cHelicopterController.h): the conversion needs the complete class.
        inline VEHICLE_CONTROL::cVehicleController *RetPtrVehicleController() const;
        void BlowUp(cGameBase *pInstigator, CHARACTER::cCharacterInterface *pAttacker, unsigned char nActivationType,
            bool bDetonateExplosive);

        // Interface overrides RuffKing declares; CD2 installs cVehicle's own tables at 0x7A0 (0x8213473C), 0x7A4
        // (0x82136BC8) and 0x7AC (0x821354E0).
        virtual void NotifyDetonation(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char);
        virtual void CreateDynamicObstacle();
        virtual unsigned char GetDynamicObstacleInput();
        // CD2 cIgnitable table slot 5 at 0x82135440, body 0x826D1B68; RuffKing names the override.
        virtual float RetFireRadius() const;
        // cScriptHost slot 4 at 0x821353FC (+0x1C), body 0x826CE500.
        virtual const char *RetName() const;
        virtual cGameBase *RetSatchelAttachObject();
        virtual void OnAttachSatchelCharge(Equip::cCWSatchelCharge *);
        virtual void OnDetachSatchelCharge(Equip::cCWSatchelCharge *);

        // Primary slots 314..441: cVehicle's own virtuals (see above).
        virtual void UpdateNetworkInterpolation(float dT); virtual void UpdateCollisionLayer(); virtual void vf316();
        // RuffKing's SetupInitiallyDamaged(float) is a virtual override (its table offset 1128); CD2's slot-317 body
        // takes the fraction in f1 and scans the four damage thresholds.
        virtual void SetupInitiallyDamaged(float fDamagedFraction);
        virtual void vf318(); virtual void vf319();
        virtual void vf320(); virtual void vf321(); virtual bool vf322(); virtual void vf323(); virtual void vf324(); virtual void vf325();
        virtual bool IsReversing(); virtual bool IsHandbrakeOn();
        // 328..338: cTransforming declares these too (its slots 5..14); cTransformingCar's and cTransformingTruck's
        // tables hold adjustor thunks to its bodies here, so the signatures are the ones those bodies have.
        virtual unsigned char vf328(); virtual unsigned char vf329(); virtual unsigned char vf330(); virtual float vf331();
        virtual short vf332(); virtual void vf333(); virtual void vf334(); virtual void vf335(int); virtual void vf336(); virtual unsigned char vf337();
        virtual void vf338(); virtual void vf339(unsigned char); virtual void vf340(); virtual void vf341(); virtual unsigned char RetNumWheels(); virtual void vf343();
        virtual void SetEngineState(const etEngineStatus eNewState); virtual void StartEngine(); virtual void StopEngine(); // CD2's vf348 receives the clump, its collision data and the names its callers pass (the transforming car/truck
        // CreateParts override 0x826B2490 calls it with m_pClump and RetCollisionData()); the base slot had no recovered signature.
        virtual bool IsFunctionallyDamaged(); virtual bool vf348(GameRenderer::cLODClump *pClump, PHYSICS::cColData *pColData, const char **, unsigned short); virtual bool LocateParts(const char **, unsigned short);
        virtual bool CreateParts(const char **, unsigned short); virtual void vf351(); virtual void vf352(); virtual void SetSteeringAngle(float); virtual float RetRoofCover(); virtual void vf355();
        virtual void vf356(); virtual void vf357(); virtual float RetSteeringAngle();
        // Slot 359, CD2 0x826B8928, which its table 0x82015B40 also holds as slot 364: inline, since the linker expanded
        // it into cLandVehicle's (0x826C4900) and kept the copy of cHelicopter's object.
        virtual float RetSteeringMaxAngle() { return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1; }
        virtual float RetTheoreticalMaxMPH();   // slot 360, CD2 0x826CC788
        // 361 and 362 follow RetTheoreticalMaxMPH as RuffKing's UpdateFunctionalDamage and UpdateVFXDamage do;
        // SpawnAttachedVFX (0x826D2F68) calls 362 when not on fire, as RuffKing's calls UpdateVFXDamage.
        virtual void UpdateFunctionalDamage(Damage::cDamage &Damage); virtual void UpdateVFXDamage(); virtual void SetEngineDamage(float); virtual float RetEngineDamage();
        // 365 is RuffKing's SetVehicleBlownUp: CD2's (0x826D2490) stores bState at m_bBlownUp (0x1110) and reads five
        // arguments, and cHelicopter's/cCar's overrides forward them all to it as RuffKing's do.
        virtual void SetVehicleBlownUp(bool bState, cGameBase *pInstigator, CHARACTER::cCharacterInterface *pAttacker,
            unsigned char nActivationType, bool bSpawningBlownUp);
        virtual void vf366();
        virtual void vf367(); virtual void vf368(); virtual void vf369(); virtual void SetPhysicsLOD(unsigned char nNewLOD); virtual void EventPhysicsLODChange(unsigned char, unsigned char); virtual bool IsOnGround();
        virtual float RetNetworkDoorOpenCloseSpeed(unsigned char nSeatIdx); virtual void vf374(); virtual void vf375(); virtual void vf376(); virtual bool CheckForReplicationActivation(unsigned int *nRetCode); virtual void vf378();
        virtual unsigned char GetForceOpenMask(); virtual void vf380(); virtual void vf381(unsigned char nNodeID); virtual bool IsLightActive(VFX::cGlobalLight *pLight, unsigned char nLightType, unsigned char nIndex); virtual void vf383(); virtual void Hide();
        virtual void Show(); virtual Damage::cVehicleDamageManager *RetVehicleDamageManager(); virtual void vf387(); virtual void vf388(); virtual PHYSICS::cNetDynamicBody::eArbitrationResult ArbitrateOwnership(unsigned char nNodeID, unsigned int TimeStamp); virtual void vf390();
        virtual void HandleDeathDamage(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char); virtual void vf392(); virtual void vf393(); virtual void vf394(); virtual void vf395(); virtual void vf396();
        virtual void vf397(); virtual void vf398(); virtual unsigned int RetNumberOfOccupants(); virtual unsigned int RetSeatsInUse(); virtual void vf401(); virtual int RetFirstAvailableSeat();
        virtual bool IsVehicleOccupied(); virtual bool IsDrivenByAI(); virtual void vf405(); virtual bool IsTyreInflated(unsigned char nWheel); virtual bool AllTyresInflated(); virtual void ActivatePoliceLights(bool bActivate);
        virtual bool CanActivatePoliceLights(); virtual bool IsAPoliceVehicle(); virtual bool RetPoliceLightsActivated(); virtual bool vf412(); virtual void vf413(); virtual void vf414();
        virtual void vf415(); virtual bool MustStop(); virtual void SetMustStop(bool); virtual bool IsOkToInteract();
        // Slots 419 (six arguments) and 420 (four), RuffKing's IsNearDoor pair; declared in reverse, as IsNearTurret.
        virtual bool IsNearDoor(CHARACTER::cCharacter *pCharacter, unsigned int nSeat, float &fDist, bool &bMirrored);
        virtual bool IsNearDoor(CHARACTER::cCharacter *pCharacter, unsigned int nSeat, float fAngleTolerance,
            float fDistanceTolerance, float &fDist, bool &bMirrored);
        
        // Slots 421 (six arguments) and 422 (four); CD2's four-argument form (0x826D79B8) calls slot 421 with the
        // prototype's entrance tolerances. MSVC places overloaded virtuals in reverse declaration order, so the
        // four-argument form is declared first (declared the other way round, the call goes to 0x698).
        virtual bool IsNearTurret(CHARACTER::cCharacter *pCharacter, unsigned int nTurret, char &nAttachPoint, float &fDist);
        virtual bool IsNearTurret(CHARACTER::cCharacter *pCharacter, unsigned int nTurret, float fAngleTolerance, float fDistanceTolerance, char &nAttachPoint, float &fDist);
        virtual void HandleTryToSwapSeatsInteractionPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); virtual void HandleTryToCloseAlterantiveDoorPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); virtual void HandleTryToCloseDoorInteractionPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); virtual void HanldTryToEjectInteractPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult);
        virtual void HandleTryToExitInteractPermisiionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); virtual void HandleTryToEnterInteractPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); virtual void vf429(); virtual void vf430(); virtual void vf431(); virtual void vf432();
        virtual bool vf433(); virtual void vf434(); virtual void vf435(); virtual void vf436(); virtual bool vf437(cNonGameBase *pObject); virtual void vf438();
        virtual void vf439(); virtual void vf440(); virtual void vf441();

        // RuffKing's; CD2 0x826D4D58 (two callers) stores the quality in the rigid body's collidable.
        void SetCollisionQuality(hkCollidableQualityType cqt);
        // The name is ours: cAgencyATV's replicated-flag helper (0x826E8950) posts this object's audio one-shots.
        Audio::cPhysicsBodyGameObject &RetVehicleAudio() { return m_VehicleAudio; }

    private:
        unsigned char m_unmodelled7B4[0x7D0 - 0x7B4];
        // RuffKing's names and types; the destructor (0x826CE0E8) destroys each of them (RuffKing order, CD2 offsets).
        Audio::cPhysicsBodyGameObject m_VehicleAudio;   // 0x7D0
        unsigned char m_unmodelled898[0x8E8 - 0x898];
        // RuffKing's name and type, 0xC before m_Msg_Data_Modified as there; SetCollisionQuality compares it.
        hkCollidableQualityType m_PrevQualityType;      // 0x8E8
        unsigned char m_unmodelled8EC[0x8F4 - 0x8EC];
        RWS::CEventId m_Msg_Data_Modified;              // 0x8F4
        unsigned char m_unmodelled8FC[0xCCC - 0x8FC];
        // RuffKing's name and type, after m_apComponentFrames[122] as there (8-byte frames from 0x8FC); HandleEvents
        // (0x826CE3F0) copies the message's controls into it. cHelicopter's slot-374 replicate body reads it.
protected:
        cVehicleControls m_VehicleControls;             // 0xCCC
private:
        // RuffKing's m_pExplosive (RuffKing 0xD48); CD2 vf280 (0x826DA608) tests it.
        ExplosionManager::cExplosive *m_pExplosive;     // 0xCE4
        unsigned char m_unmodelledCE8[0xCE9 - 0xCE8];
        // RuffKing names; CD2 offsets from StopEngine (0x826D2070), GetForceOpenMask (0x826DAA60), SetPhysicsLOD
        // (0x826DA0D8) and StartEngine (0x826D2028).
        bool m_bEngineShutdown;                         // 0xCE9
        unsigned char m_unmodelledCEA[0xCEC - 0xCEA];
        // RuffKing's name, three bytes after m_bEngineShutdown as there; RetCollidableQuality (0x826D93F0) tests it.
        bool m_bPlayerInteracting;                      // 0xCEC
        unsigned char m_unmodelledCED[0xD08 - 0xCED];
        Fun_Runtime::cSafeDeletablePointer<VEHICLE_CONTROL::cVehicleController> m_pVehicleController;   // 0xD08
        unsigned char m_unmodelledD18[0xD54 - 0xD18];
        Damage::cVehicleDamageManager m_VehicleDamageManager;                           // 0xD54
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pExplosionInstigator;           // 0x10E0
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacterInterface> m_pExplosionAttacker;  // 0x10F0
        unsigned char m_unmodelled1100[0x1108 - 0x1100];
    protected:
        Damage::cCollisionDamageListener m_ColDamageListener;                           // 0x1108
    protected:
        // RuffKing's name; cLandVehicle's IsFunctionallyDamaged (0x826C25D8) tests it between the engine state and the
        // wheel damage, as RuffKing's does.
        bool m_bBlownUp;                                // 0x1110
    private:
        unsigned char m_unmodelled1111[0x1115 - 0x1111];
        bool m_ForceOpen[4];                            // 0x1115
        unsigned char m_nJuggleLastNode;                // 0x1119
        unsigned char m_nJuggleCount;                   // 0x111A
        unsigned char m_nJuggleNodeStatus;              // 0x111B
        unsigned char m_nPhysicsLOD;                    // 0x111C
    protected:
        // Protected in RuffKing; cAgencySquadChopper replicates both (0x826F5AE8, 0x826F5C58).
        etEngineStatus m_eEngineState;                  // 0x1120
        float m_fEngineStateTime;                       // 0x1124
    private:
        // RuffKing's name; HandleEvents (0x826CE3F0) compares the message's ID with it and the destructor (0x826CE0E8)
        // unlinks and unregisters it.
        RWS::CEventId m_Msg_Vehicle_Controls;           // 0x1128
        // RuffKing's names and types, in its order after m_Msg_Vehicle_Controls up to m_fEngineHazeTimer (CD2's offsets
        // 0x68 below RuffKing's); EventTriggerEndFire (0x826D1800) releases the engine and fire-point effects and
        // clears the effect ID.
        int m_nCurrentEngineEffectId;                   // 0x1130
        VFX::cParticleEffectInstance *m_pEngineVFXInstance;         // 0x1134
        VFX::cParticleEffectInstance *m_pEngineHazeInstance;        // 0x1138
        VFX::cParticleEffectInstance *m_apFirePointInstance[2];     // 0x113C
        cFrame m_aFirePointFrames[2];                   // 0x1144
        float m_fExplosionTimer;                        // 0x1154
        float m_fExplosionTimerStart;                   // 0x1158
        float m_fEngineHazeTimer;                       // 0x115C
        unsigned char m_unmodelled1160[0x1180 - 0x1160];
    protected:
        // cLandVehicle's StopEngine (0x826C5CF0) checks the first seat's occupant.
        Fun_Runtime::cVectorip<cVehicleSeat *, 6> m_VehicleSeats;
    private:
        cVehicleSeat m_VehicleSeatData[6];              // 0x11B0 (RuffKing's name)
        unsigned char m_unmodelled13D8[0x1410 - 0x13D8];
        // RuffKing's name and type; CD2's RetVehicleTurret (0x826D5020).
        Fun_Runtime::cVectorip<cVehicleTurret, 3> m_VehicleTurrets;   // 0x1410
        unsigned char m_unmodelled15C0[0x15C4 - 0x15C0];
        // Not in RuffKing; CD2's RetName override (0x826CE500, cScriptHost slot 4) returns its c_str(). Name ours.
        Fun_Runtime::cStringc m_strName;                // 0x15C4
        unsigned char m_unmodelled15E0[0x15E6 - 0x15E0];
        unsigned short m_nSystemGroup;                  // 0x15E6
        // RuffKing's m_fInitialDamageFraction (its 0x1608); CD2's constructor stores 0.0 here, Init clears the flag
        // after it, and SetupInitiallyDamaged stores its argument and sets the flag before breaking the engine.
        float m_fInitialDamageFraction;                 // 0x15E8
        unsigned char m_unmodelled15EC[0x15F5 - 0x15EC];
        bool m_bInitiallyBroken;                        // 0x15F5
        unsigned char m_unmodelled15F6[0x15F7 - 0x15F6];
        bool m_bIsBeingHiJackedByAI;                    // 0x15F7
        unsigned char m_unmodelled15F8[0x15F9 - 0x15F8];
        // RuffKing's name; IsSeatDoorLocked returns it whatever the seat (inlined by CD2's IsOkToInteract).
        bool m_bDoorLocked;                             // 0x15F9
        unsigned char m_unmodelled15FA[0x1608 - 0x15FA];
        // Read by vf430, vf432 and vf433 (CD2 0x826DEAF0, 0x8239FCF0, 0x823655F0): a timer accumulated from the frame
        // delta, the 0/1/2 state that gates it, and the started flag vf430/vf432 set. No reference name; these
        // descriptive names are ours.
        float m_fNetSquadTimer;                         // 0x1608
        int m_nNetSquadState;                           // 0x160C
        bool m_bNetSquadActive;                         // 0x1610
        // CD2's ten 0x10-byte attached-VFX records run to the end of the class (0x16A0..0x1740); the release bodies
        // 0x826D2B48/0x826D2C28 show the instance pointer at +0, a float at +4 and a byte flag word at +8. Names ours.
        struct tAttachedVFX
        {
            VFX::cParticleEffectInstance *m_pInstance;  // 0
            float m_fValue;                             // 4
            unsigned char m_nFlags;                     // 8
            unsigned char m_unmodelled9[0x10 - 9];      // 9
            void Release();                             // CD2 0x826D2C28
            void Terminate();                           // CD2 0x826D2B48
        };
        unsigned char m_unmodelled1611[0x16A0 - 0x1611];
        tAttachedVFX m_aAttachedVFX[10];                // 0x16A0

        // CD2: cVehicle's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x826CDBA8
        virtual bool EnterPhysicalState(); // 7: 0x826D2618
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x826CE428
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x826D1DB0
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x826CD290
        virtual void TickUpdate(float fDeltaTime); // 23: 0x822D2598
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x822FAE98
        virtual void LeavePhysicalState(); // 27: 0x826D2890
        virtual void Slot30(); // 30: 0x826D2610
        virtual bool EnterRenderableState(eResourcesType); // 31: 0x826D2A18
        virtual Fun_Runtime::RetVal Slot37(); // 37: 0x822ED9B8
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &); // 38: 0x826CD740
        virtual Fun_Runtime::RetVal TermForReuse(); // 39: 0x82303020
        virtual bool TestIsWithinRadius(Fun_Runtime::Vec2 vPos, float fRadiusSq); // 60: 0x826CD9F8
        virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity); // 61: 0x8272C3E8
        virtual void vf72(); // 72: 0x826D0C18
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x823BA1C0
        virtual void ApplyFirearmsDamageEffect(Damage::cDamage &); // 86: 0x826D02C0
        virtual void ApplyFightingDamageEffect(Damage::cDamage &); // 87: 0x823B7280
        virtual void ApplyUVLightDamageEffect(Damage::cDamage &); // 91: 0x826D0910
        virtual void ApplyBlastDamageEffect(Damage::cDamage &, bool); // 92: 0x821F2308
        virtual void ApplyAcidDamageEffect(Damage::cDamage &); // 93: 0x821D71C0
        virtual bool CalcHitMaterial(Fun_Runtime::Vec3 &HitPos, PHYSICS::cCustomMaterial *pMaterial); // 96: 0x826D1748
        virtual void UpdateSimDetails(); // 114: 0x822EFF00
        virtual float RetHardLockTargetDelay() const; // 132: 0x826DAA30
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x826D3098
        virtual void vf142(); // 142: 0x822849D0
        virtual bool HandlePriorityCollision(PHYSICS::cBody *pOtherBody); // 145: 0x822849F8
        virtual void CreateHavokPhysics(); // 153: 0x821D0CD0
        virtual void DeleteHavokPhysics(); // 154: 0x826AB0F0
        virtual hkCollidableQualityType RetCollidableQuality(hkMotion::MotionType); // 156: 0x826D93F0
        virtual void CollisionEvent(float fDamage, PHYSICS::cBody *pOtherObject); // 157: 0x826D4948
        virtual CHARACTER::cCharacterInterface *RetSelfActivator(); // 163: 0x822F2B50
        virtual unsigned char RetSelfActivationType(); // 164: 0x8226AB60
        virtual bool IsSelfActivated(); // 167: 0x826D9308
        virtual bool SetCollisionFilter(int nNewFilter, bool bUpdateWorld, bool bUpdateDamageManager); // 183: 0x8228E650
        virtual unsigned char RetCollisionLayer(); // 196: 0x826D4DB0
        virtual void SetRecentlyAffectedByExplosion(bool); // 211: 0x822B2E88
        virtual void ContactPointAdded(hkContactPointAddedEvent &event, PHYSICS::cCustomMaterial *pMaterial, float fVelocity, PHYSICS::cBody *pOtherBody); // 212: 0x8229C2B8
        virtual void ContactPointRemoved(hkContactPointRemovedEvent &event); // 213: 0x826DA4B0
        virtual void ContactProcess(hkContactProcessEvent &event); // 215: 0x826DA108
        virtual bool LocateCollisionModel(PHYSICS::cBodyCinfo *pConstructInfo, PHYSICS::cColData *pData); // 217: 0x826CFEC8
        virtual float RetFwdMPH(); // 240: 0x826B8918
        virtual Damage::eDamageSubType RetDamageSubType(); // 241: 0x826AB178
        virtual unsigned char RetCollisionPriority(); // 242: 0x826AB0E8
        virtual void SetCollisionPriority(unsigned char nPriority); // 243: 0x822AEAA8
        virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying); // 254: 0x826D4A40
        virtual void ImpactAudio(float fDeltaVelocity); // 258: 0x823B0A90
        virtual void ScrapeAudio(float fRelativeVelocity); // 259: 0x821FF1F8
        virtual void PickUpAudio(); // 260: 0x826DD358
        virtual void WaterEntryAudio(float); // 261: 0x826DD370
        virtual void WaterExitAudio(float); // 262: 0x826DD3C8
        virtual bool ShouldWeGiveInteractPermission(cNonGameBase *pNonGameBase, PHYSICS::cDynamicBodyInteractionData *pInteractionData); // 263: 0x826D7EB8
        virtual void HandleInteraction(cNonGameBase *pNonGameBase, PHYSICS::cDynamicBodyInteractionData *pInteractionData); // 264: 0x826D7FA0
        virtual void HandleInteractionFinished(cNonGameBase *pNonGameBase, PHYSICS::cDynamicBodyInteractionData *pInteractionData); // 265: 0x826D86A0
        virtual cFrame RetStartFrame(GameRenderer::cLODClump &pClump); // 266: 0x826D20E8
        virtual void EnterGhostState(); // 271: 0x826D4990
        // The explosive's IsInDangerZone test against the vehicle's own position (CD2 0x826DA608 calls 0x823B8418).
        virtual bool vf280(const Fun_Runtime::Vec3 &vecPos); // 280: 0x826DA608
        virtual void vf281(); // 281: 0x826DA678
        virtual void vf282(); // 282: 0x826AB170
        virtual bool CanBeCarriedBy(CHARACTER::cCharacter *pCharacter); // 283: 0x826DECE0
        virtual bool ShouldHaveObjectPathPhantom(); // 288: 0x82311E28
        virtual void CreateObjectPathPhantom(); // 290: 0x826D9408
        virtual void SpawnAttachedVFX(); // 295: 0x826D2F68
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x826D2CF8
        virtual bool CanDoViewFrustumCheck(); // 298: 0x8288FB78
        virtual void EndInterpolationOptional(); // 304: 0x826DAA40
        virtual void SetDeletingReason(char); // 309: 0x826AB150
        virtual char GetDeletingReason(); // 310: 0x826AB158
        virtual void HandleEvents(RWS::CMsg &); // CEventHandler 5: 0x826CE3F0
        virtual bool IsA(Fun_Runtime::cClass const &) const; // cRegisteredClass 1: 0x8227B680
        virtual void SetNetRole(etNetRole); // cNetRoleObject 1: 0x826DDB08
        virtual void CalculateRelevancy(int); // cReplicatedClass 2: 0x826DC898
        virtual void CalculateLOD(int); // cReplicatedClass 3: 0x826DC960
        virtual bool IsSequential() const; // cReplicatedClass 6: 0x827E56A8
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x826DB750
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x826DBAC0
        virtual void ReplicateHeaderData(); // cReplicatedClass 10: 0x826DB570
        virtual bool IsOwnedLocally(); // cReplicatedClass 14: 0x82537F88
        virtual unsigned int GetNumObjectIDBits() const; // cReplicatedClass 16: 0x82882258
        virtual void SetPingedFieldStatesForNode(unsigned char); // cReplicatedClass 20: 0x826CE5A0
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const; // cReplicatedClass 22: 0x8288F788
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x8288DF60
        virtual Fun_Runtime::cScriptTypeRegistration const * RetScriptTypeRegistration() const; // cSafeDeletable 1: 0x826AB0D8
    protected:
        virtual Fun_Runtime::Vec3 RetIgnitablePosition() const; // cIgnitable 4: 0x826D1A18
        virtual bool CanDoFireDamage() const; // cIgnitable 6: 0x827E56A8
        virtual void EventTriggerStartFire(CHARACTER::cCharacter *); // cIgnitable 10: 0x826D17E8
        virtual void EventTriggerEndFire(); // cIgnitable 12: 0x826D1800
    private:
        // CD2: cVehicle's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
    protected:
        // RuffKing's marker reference of one light (4 bytes; cLandVehicle's arrays of them are at RuffKing's offsets).
        struct tMarkerInfo
        {
            unsigned char nComponentId;
            unsigned char nIndex;
            unsigned char nComponentId2;
            unsigned char nIndex2;
        };
        // CD2 slot 492 (cCar's and the transforming classes' overrides) returns this pair by value: the clump at
        // +0xF4 and a one-byte state. CD2 0x826B4750 stores {m_pClump, 0x28}; the name is ours. Built with a
        // constructor at each return: cTransformingCar::vf492 (0x826B0108) stores the clump after reading the level
        // flag, as one construction per branch compiles (a shared clump store before the test is hoisted above it).
        struct tRenderableInfo
        {
            GameRenderer::cLODClump *m_pClump;
            unsigned char m_nState;
            tRenderableInfo(GameRenderer::cLODClump *pClump, unsigned char nState) : m_pClump(pClump), m_nState(nState) {}
        };
        // RuffKing's inline helper (its COMDAT copy 0x828CF4B0); CD2 inlines it into cLandVehicle::CanTurnOnExhaustFumes
        // (0x826C2BB0).
        bool IsEngineActive() { return m_eEngineState != eENG_OFF && m_eEngineState != eENG_BROKEN; }
        // RuffKing declares it (no out-of-line copy).
        unsigned char RetPhysicsLOD() { return m_nPhysicsLOD; }
        // RuffKing's helpers (out of line there). CD2 calls IsUpRight (0x823A1B58), IsDoorAngleOk (0x822FD2A8) and
        // IsInFadeToDeleteFinalStage (0x8239FD30); it inlines IsSufficientlyInWater and IsSeatDoorLocked into both
        // cVehicle's and cHelicopter's IsOkToInteract and has no copy of them.
        bool IsUpRight();
        bool IsDoorAngleOk();
        // RuffKing's; CD2's EventTriggerStartFire tail-calls 0x8231C688 with the effect ID, as RuffKing's does.
        void SpawnEngineVFX(int nEffectId);
        // RuffKing's; CD2 0x822FDDF0, which SpawnAttachedVFX calls for a blown-up vehicle, as RuffKing's does.
        void SpawnFirePoints(int nEffectId);
        // RuffKing's (out of line there, 0x82B40978); CD2's HandleEvents inlines the copy.
        void SetControls(cVehicleControls &VehicleControls) { m_VehicleControls = VehicleControls; }
    public:
        bool IsInFadeToDeleteFinalStage();
        bool IsSufficientlyInWater() { return IsInWater() && m_pBuoyancyAction && m_pBuoyancyAction->m_bInWater; }
        bool IsSeatDoorLocked(unsigned int) { return m_bDoorLocked; }
    protected:
        // RuffKing's light helpers; cLandVehicle's light virtuals call CD2 0x82269110 and 0x821D1508 with these
        // arguments.
        void AddVehicleLight(VFX::cGlobalLight **paLight, tMarkerInfo *aInfo, unsigned char nCount, char nType); // CD2 0x826DDE40
        void TurnOnVehicleLight(VFX::cGlobalLight **paLight, tMarkerInfo *aInfo, unsigned char nCount, eVehicleLightType eType);
        void TurnOffVehicleLights(VFX::cGlobalLight **paLight, tMarkerInfo *aInfo, unsigned char nCount);
        // RuffKing's, out of line there; CD2 expands it nine times in cLandVehicle::RemoveVehicleLights (0x826C2288) and
        // keeps no copy (every caller of ReturnLight is another function).
        void RemoveVehicleLight(VFX::cGlobalLight **paLight, unsigned char nCount)
        {
            for (unsigned char i = 0; i < nCount; ++i)
                VFX::cGlobalLightManager::ReturnLight(&paLight[i]);
        }
        // Burn's name; CD2 0x826DE038. The transforming car's and truck's UpdateLightVFX (0x826AF600,
        // 0x826B4578) call it for their two light sets and the tail, reverse and brake sets.
        void UpdateVehicleLight(VFX::cGlobalLight **paLight, tMarkerInfo *aInfo, unsigned char nCount);
        // RuffKing's cHelicopter helper; CD2 0x826BB670 holds one copy that cHelicopter's and cAgencySquadChopper's
        // TurnOnLights both call with their own `this`, so it takes no marker array and lives on cVehicle here.
        void TurnOnVehicleLights(VFX::cGlobalLight **paLight, unsigned char nCount, eVehicleLightType eType);
        // RuffKing's name and signature. CD2 0x826DDFB0 takes the array in r3 (callers pass a member array's
        // address, not this), so it is static; the count follows the float's shadow register in r5.
        static void SetVehicleLightAlpha(VFX::cGlobalLight **paLight, float fAlpha, unsigned char nCount);
        // Slot 26: CD2's cVehicle table holds 0x826DA5B8, which cProp's table shares (identical bodies folded).
        virtual void UpdateRenderMatrix();
    private:
        CD2_LAYOUT_CHECKS(cVehicle,
            CD2_SIZE(cVehicle, 0x1740)
            CD2_OFFSET(cVehicle, m_bIsBeingHiJackedByAI, 0x15F7)
            CD2_OFFSET(cVehicle, m_bDoorLocked, 0x15F9)
            CD2_OFFSET(cVehicle, m_VehicleSeats, 0x1180)
            CD2_OFFSET(cVehicle, m_VehicleTurrets, 0x1410)
            CD2_OFFSET(cVehicle, m_strName, 0x15C4)
            CD2_OFFSET(cVehicle, m_VehicleAudio, 0x7D0)
            CD2_OFFSET(cVehicle, m_PrevQualityType, 0x8E8)
            CD2_OFFSET(cVehicle, m_Msg_Data_Modified, 0x8F4)
            CD2_OFFSET(cVehicle, m_VehicleControls, 0xCCC)
            CD2_OFFSET(cVehicle, m_pVehicleController, 0xD08)
            CD2_OFFSET(cVehicle, m_VehicleDamageManager, 0xD54)
            CD2_OFFSET(cVehicle, m_pExplosionInstigator, 0x10E0)
            CD2_OFFSET(cVehicle, m_pExplosionAttacker, 0x10F0)
            CD2_OFFSET(cVehicle, m_ColDamageListener, 0x1108)
            CD2_OFFSET(cVehicle, m_VehicleSeatData, 0x11B0)
            CD2_OFFSET(cVehicle, m_Msg_Vehicle_Controls, 0x1128)
            CD2_OFFSET(cVehicle, m_bEngineShutdown, 0xCE9)
            CD2_OFFSET(cVehicle, m_bPlayerInteracting, 0xCEC)
            CD2_OFFSET(cVehicle, m_bBlownUp, 0x1110)
            CD2_OFFSET(cVehicle, m_ForceOpen, 0x1115)
            CD2_OFFSET(cVehicle, m_nPhysicsLOD, 0x111C)
            CD2_OFFSET(cVehicle, m_eEngineState, 0x1120)
            CD2_OFFSET(cVehicle, m_nCurrentEngineEffectId, 0x1130)
            CD2_OFFSET(cVehicle, m_apFirePointInstance, 0x113C)
            CD2_OFFSET(cVehicle, m_aFirePointFrames, 0x1144)
            CD2_OFFSET(cVehicle, m_fEngineHazeTimer, 0x115C)
            CD2_OFFSET(cVehicle, m_nSystemGroup, 0x15E6)
            CD2_OFFSET(cVehicle, m_fInitialDamageFraction, 0x15E8)
            CD2_OFFSET(cVehicle, m_bInitiallyBroken, 0x15F5)
            CD2_OFFSET(cVehicle, m_fNetSquadTimer, 0x1608)
            CD2_OFFSET(cVehicle, m_nNetSquadState, 0x160C)
            CD2_OFFSET(cVehicle, m_bNetSquadActive, 0x1610)
            CD2_OFFSET(cVehicle, m_aAttachedVFX, 0x16A0))
    };
}

// Declared in CHARACTER/cActionManagerCharacterStateInfo.h; defined here, where cVehicle is complete.
inline Vehicle::cVehicle *CHARACTER::cActionManagerCharacterStateInfo::RetVehicle() const
{
    return m_pVehicle;
}

#endif // VEHICLE_CVEHICLE_H
