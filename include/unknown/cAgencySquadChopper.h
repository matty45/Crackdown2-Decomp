#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cAgencySquadChopper (Crackdown 2): STAND-IN. Base Vehicle::cVehicle: CD2's inheritance registrar (0x82FEBD00)
// names it and the constructor (0x826EEEF8) calls cVehicle's (0x826CCD70) first. StaticCreateClass (0x826EDBC8) builds
// cClass(0x12066, "cAgencySquadChopper", 0x2360); 0x2360 is the size its registrar gives. Own fields not modelled.
#ifndef UNKNOWN_CAGENCYSQUADCHOPPER_H
#define UNKNOWN_CAGENCYSQUADCHOPPER_H

#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "Vehicle/cVehicle.h"
#include "Vehicle/cPintleMount.h"
#include "Vehicle/cFixedVehicleTurret.h"
#include "Audio/cExhaustGameObject.h"
#include "gom/cPointOfInterest.h"
#include "PHYSICS/cDynamicBodyInteractionData.h"

class hkShapePhantom;

namespace unknown
{
    class cAgencySquadChopper : public Vehicle::cVehicle
    {
    public:
        // CD2 0x826EEEF8; the placement factory (0x826EDB60) forwards only this.
        cAgencySquadChopper();
        // CD2 0x826EDB50: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826ED9F0 / 0x826EDA00: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 spawning initializer 0x82FEBDB8 names placement factory 0x826edb60.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcAgencySquadChopperClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2's deleting destructor (0x826EF500) is slot 0 of the primary table (0x821378E8).
        virtual ~cAgencySquadChopper();

        // The other slots where CD2's table differs from cVehicle's; names and signatures are the bases'. Slot 360 holds
        // cHelicopter's RetTheoreticalMaxMPH body (0x826B8AF8), 423 and 426 the bodies cHelicopter's table also has.
        virtual Fun_Runtime::RetVal Term(); // 6: 0x826F2870
        virtual void Slot13(); // 13: 0x826F2C30
        virtual Fun_Runtime::RetVal Init(GOM::cSpawner const *); // 18: 0x826EFDF8
        virtual void TickUpdate(float fDeltaTime); // 23: 0x826F33D8
        virtual void Slot24(); // 24: 0x826F5E98
        virtual void LeaveRenderableState(); // 32: 0x826F5A98
        virtual Fun_Runtime::RetVal Slot37(); // 37: 0x826F2B48
        virtual Fun_Runtime::RetVal Reinitialise(GOM::cSpawner const *); // 38: 0x826F2988
        virtual Fun_Runtime::RetVal TermForReuse(); // 39: 0x826F28F0
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x826F2EB8
        virtual GOM::cPointOfInterest *RetPointOfInterest(int nPoint); // 122: 0x826F7B20
        virtual unsigned char RetNumPointsOfInterest(); // 123: 0x826F7B18
        virtual void vf127(); // 127: 0x826F77E8
        virtual void vf217(); // 217: 0x826F8FA0
        virtual void ProcessDynamicObjectTerm(unsigned char nNodeID, bool bForceDelete); // 305: 0x826F5E68
        virtual void UpdateCollisionLayer(); // 315: 0x826F35B0
        virtual void vf319(); // 319: 0x8288FB78
        virtual bool vf322(); // 322: 0x826EDB78
        virtual void vf325(); // 325: 0x8288FB78
        virtual void vf340(); // 340: 0x826F7A70
        virtual void vf341(); // 341: 0x826F7B10
        virtual void StartEngine(); // 345: 0x82580578
        virtual float RetTheoreticalMaxMPH(); // 360: 0x826B8AF8
        virtual void vf365(); // 365: 0x826F8340
        virtual bool IsOnGround(); // 372: 0x826F7A68
        virtual bool CheckForReplicationActivation(unsigned int *nRetCode); // 377: 0x826F5C50
        virtual void vf380(); // 380: 0x826F0910
        virtual void HandleDeathDamage(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char); // 391: 0x826F8060
        virtual void vf395(); // 395: 0x827E56A8
        virtual void vf413(); // 413: 0x826F0288
        virtual void vf414(); // 414: 0x8288FB78
        virtual void vf415(); // 415: 0x827E56A8
        virtual bool IsOkToInteract(); // 418: 0x826F7B88
        virtual void HandleTryToSwapSeatsInteractionPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); // 423: 0x826F7B50
        virtual void HanldTryToEjectInteractPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); // 426: 0x826F7B68
        virtual void HandleTryToExitInteractPermisiionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult); // 427: 0x826F7B80
        virtual void vf436(); // 436: 0x827E56A8
        virtual bool vf437(cNonGameBase *pObject); // 437: 0x826EF708
        virtual void vf438(); // 438: 0x826EF680
        virtual void vf439(); // 439: 0x826EF550
        // cReplicatedClass / CEventHandler overrides (CD2's secondary tables 0x82138078 / 0x82137FDC).
        virtual void CalculateLOD(int nNodeID);                 // cReplicatedClass 3: 0x826BD6C0
        virtual void ReplicateInitialFields();                  // cReplicatedClass 8: 0x826F5AE8
        virtual void ReplicateFields();                         // cReplicatedClass 9: 0x826F5C58
        virtual unsigned int GetMaxReplicatedFields() const;    // cReplicatedClass 23: 0x8288B600
        virtual void HandleEvents(RWS::CMsg &);                 // CEventHandler 5: 0x826EFC90
        // Own virtuals 442..444, in cHelicopter's order and with its names: 443 (0x826EDBB0) indexes m_aTurrets as
        // cHelicopter's RetPintleMount does, 442 holds the shared false stub.
        virtual cGameBase *RetCarrierObject();
        virtual Vehicle::cPintleMount *RetPintleMount(unsigned char nIdx);
        virtual void vf444();                                                   // 444: 0x826EF750

        // CD2 0x826F91B0 (three callers in this file); the name is ours.
        void ReenterPhysicalState();
        // CD2 0x826F8000; the same body as cCar::TerminatePintleMounts, over this class's three mounts.
        void TerminatePintleMounts(bool bSpawnBlownUp);
        // CD2 0x826F93D8; RuffKing's cHelicopter name. Releases m_pBladePhantom.
        void ReleaseBladePhantom();
        // RuffKing's cHelicopter names: its HandleEvents turns the lights on at dusk and off at dawn, as CD2's
        // (0x826EFC90) calls these two. RuffKing's TurnOnLights takes a bForce flag; CD2's (0x826F1248) reads no
        // argument and its caller passes none. TurnOffLights is 0x826F12C0.
        void TurnOnLights();
        void TurnOffLights(bool bForce);
        // CD2 0x826F9430, the last update of the post-tick slot (24, 0x826F5E98), as RuffKing's cHelicopter ends its
        // PostTickUpdate with UpdateTurretWeaponState; it walks the five turrets. ReplicateInitialFields calls it with
        // 1.0f. RuffKing's also takes a bDoOrientationUpdate flag, which CD2's does not read.
        void UpdateTurretWeaponState(float fDeltaTime);
        // CD2 0x826F35B8 (4640 bytes): the engine-running update (0x826F31F8) calls it with its time step, and
        // ReplicateFields with 0.0f after applying m_b1AAD from an initial packet. The name is ours.
        void UpdateDeployment(float fDeltaTime);

    private:
        // As cHelicopter's (RuffKing's name); the destructor (0x826EFB58) destroys it.
        Audio::cExhaustGameObject m_ExhaustWwiseGameObject;                     // 0x1740
        // Names and array count as cHelicopter's (RuffKing): CD2's RetPointOfInterest (0x826F7B20) bounds the index by
        // the byte at 0x17E8 and steps 0x30-byte points from 0x17F0, as cHelicopter's does (its count is at 0x17EA).
        unsigned char m_nPoiCount;                                              // 0x17E8
        unsigned char m_unmodelled17E9[0x17F0 - 0x17E9];
        GOM::cPointOfInterest m_POI[7];                                         // 0x17F0
        unsigned char m_unmodelled1940[0x194C - 0x1940];
        // RuffKing's cHelicopter name and type (its field is 0x18AC, CD2's 0x194C); ReleaseBladePhantom frees it.
        hkShapePhantom *m_pBladePhantom;                                        // 0x194C
        unsigned char m_unmodelled1950[0x1A3C - 0x1950];
        // The name is ours: LeaveRenderableState (0x826F5A98) skips the base call while this byte is set.
        bool m_bLeaveRenderableStateGuard;                                      // 0x1A3C
        unsigned char m_unmodelled1A3D[0x1A8C - 0x1A3D];
        // Names ours. ReplicateFields (0x826F5C58), on an initial packet, sets the five values at 0x1AB0..0x1AC0 from
        // the five below while m_b1AAD is clear, or all five to m_f1A8C while it is set, then calls UpdateDeployment.
        float m_f1A8C;                                                          // 0x1A8C
        float m_f1A90;                                                          // 0x1A90
        float m_f1A94;                                                          // 0x1A94
        float m_f1A98;                                                          // 0x1A98
        unsigned char m_unmodelled1A9C[4];
        float m_f1AA0;                                                          // 0x1AA0
        float m_f1AA4;                                                          // 0x1AA4
        unsigned char m_unmodelled1AA8[0x1AAD - 0x1AA8];
        // Replicated as field 0x22 (ReplicateInitialFields 0x826F5AE8, ReplicateFields 0x826F5C58). Name ours.
        bool m_b1AAD;                                                           // 0x1AAD
        unsigned char m_unmodelled1AAE[0x1AB0 - 0x1AAE];
        float m_f1AB0;                                                          // 0x1AB0
        float m_f1AB4;                                                          // 0x1AB4
        float m_f1AB8;                                                          // 0x1AB8
        float m_f1ABC;                                                          // 0x1ABC
        float m_f1AC0;                                                          // 0x1AC0
        unsigned char m_unmodelled1AC4[0x1AF0 - 0x1AC4];
        // Five cFixedVehicleTurrets (0x90 bytes each): ReplicateInitialFields (0x826F5AE8) repeats the body of the
        // turret's ReplicateInitialFields for each, and ReplicateFields (0x826F5C58) calls its ReplicateFields
        // (0x826B7E88) with the matching byte of the array after them. Names ours.
        Vehicle::cFixedVehicleTurret m_aFixedTurrets[5];                        // 0x1AF0
        bool m_abFixedTurretIgnoreReceived[5];                                  // 0x1DC0
        unsigned char m_unmodelled1DC5[0x1DD0 - 0x1DC5];
        // Name as cHelicopter's (RuffKing); RetPintleMount (0x826EDBB0) steps 0x150 bytes. Three: slot 322 (0x826EDB78)
        // tests the first word of each of three, and the destructor (0x826EFB58) frees a string in each of three.
        Vehicle::cPintleMount m_aTurrets[3];                                    // 0x1DD0
        unsigned char m_unmodelled21C0[0x2341 - 0x21C0];
        // The name is ours: ReenterPhysicalState (0x826F91B0) re-enters physical state while this byte is set.
        bool m_bReenterPhysicalState;                                            // 0x2341
        unsigned char m_unmodelled2342[0x2360 - 0x2342];

        CD2_LAYOUT_CHECKS(cAgencySquadChopper,
            CD2_SIZE(cAgencySquadChopper, 0x2360)
            CD2_OFFSET(cAgencySquadChopper, m_ExhaustWwiseGameObject, 0x1740)
            CD2_OFFSET(cAgencySquadChopper, m_nPoiCount, 0x17E8)
            CD2_OFFSET(cAgencySquadChopper, m_POI, 0x17F0)
            CD2_OFFSET(cAgencySquadChopper, m_aTurrets, 0x1DD0)
            CD2_OFFSET(cAgencySquadChopper, m_bLeaveRenderableStateGuard, 0x1A3C)
            CD2_OFFSET(cAgencySquadChopper, m_f1A8C, 0x1A8C)
            CD2_OFFSET(cAgencySquadChopper, m_f1AA4, 0x1AA4)
            CD2_OFFSET(cAgencySquadChopper, m_b1AAD, 0x1AAD)
            CD2_OFFSET(cAgencySquadChopper, m_f1AC0, 0x1AC0)
            CD2_OFFSET(cAgencySquadChopper, m_aFixedTurrets, 0x1AF0)
            CD2_OFFSET(cAgencySquadChopper, m_abFixedTurretIgnoreReceived, 0x1DC0)
            CD2_OFFSET(cAgencySquadChopper, m_bReenterPhysicalState, 0x2341))
    };
}

#endif // UNKNOWN_CAGENCYSQUADCHOPPER_H
