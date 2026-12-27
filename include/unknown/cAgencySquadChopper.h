#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cAgencySquadChopper (Crackdown 2): STAND-IN. Base Vehicle::cVehicle: CD2's inheritance registrar (0x82FEBD00)
// names it and the constructor (0x826EEEF8) calls cVehicle's (0x826CCD70) first. StaticCreateClass (0x826EDBC8) builds
// cClass(0x12066, "cAgencySquadChopper", 0x2360); 0x2360 is the size its registrar gives. Own fields not modelled.
#ifndef UNKNOWN_CAGENCYSQUADCHOPPER_H
#define UNKNOWN_CAGENCYSQUADCHOPPER_H

// cVehicle.h reaches CHARACTER/cCharacter.h, which names PLAYER::cPlayer; declare the namespace first.
namespace PLAYER { class cPlayer; }

#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "Vehicle/cVehicle.h"
#include "Vehicle/cPintleMount.h"
#include "Vehicle/cFixedVehicleTurret.h"
#include "Audio/cExhaustGameObject.h"
#include "gom/cPointOfInterest.h"
#include "PHYSICS/cDynamicBodyInteractionData.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cParticleEffectManager.h"
#include "VFX/cGlobalLight.h"
#include "VFX/cGlobalLightManager.h"
#include "VFX/cAfterlightRounded.h"

class hkShapePhantom;
namespace VFX { class cParticleEffectInstance; }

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
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x826F2C30
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x826EFDF8
        virtual void TickUpdate(float fDeltaTime); // 23: 0x826F33D8
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x826F5E98
        virtual void LeaveRenderableState(); // 32: 0x826F5A98
        virtual Fun_Runtime::RetVal Slot37(); // 37: 0x826F2B48
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &); // 38: 0x826F2988
        virtual Fun_Runtime::RetVal TermForReuse(); // 39: 0x826F28F0
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x826F2EB8
        virtual GOM::cPointOfInterest *RetPointOfInterest(int nPoint); // 122: 0x826F7B20
        virtual unsigned char RetNumPointsOfInterest(); // 123: 0x826F7B18
        virtual void SetUpPointsOfInterest(); // 127: 0x826F77E8
        virtual bool LocateCollisionModel(PHYSICS::cBodyCinfo *pConstructInfo, PHYSICS::cColData *pData); // 217: 0x826F8FA0
        virtual void ProcessDynamicObjectTerm(unsigned char nNodeID, bool bForceDelete); // 305: 0x826F5E68
        virtual void UpdateCollisionLayer(); // 315: 0x826F35B0
        virtual void vf319(); // 319: 0x8288FB78
        virtual bool vf322(); // 322: 0x826EDB78
        virtual void vf325(); // 325: 0x8288FB78
        virtual void vf340(); // 340: 0x826F7A70
        virtual void vf341(); // 341: 0x826F7B10
        virtual void StartEngine(); // 345: 0x82580578
        virtual float RetTheoreticalMaxMPH(); // 360: 0x826B8AF8
        virtual void SetVehicleBlownUp(bool bState, cGameBase *pInstigator, CHARACTER::cCharacterInterface *pAttacker,
            unsigned char nActivationType, bool bSpawningBlownUp); // 365: 0x826F8340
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

        // CD2 0x826F91B0 (three callers in this file); RuffKing's cHelicopter name and body.
        void RebuildPhysicsForCollisionChanges();
        // CD2 0x826F5848; RuffKing's cHelicopter name: its SetVehicleBlownUp calls DestroyBlades first, as CD2's
        // (0x826F8340) calls this.
        void DestroyBlades();
        // RuffKing's cHelicopter name; CD2 expands it in SetVehicleBlownUp (0x826F8340) and UpdateDeployment
        // (0x826F35B8), each storing both bytes unconditionally (RuffKing's stores them only on a change).
        void SetLegComponentCollisionMask(bool bEnable)
        {
            bool bNewState = bEnable && !m_bSpecialCasePreventLegCollision;
            m_bCollisionStateChanged = bNewState != m_bLegCollisionEnabled;
            m_bLegCollisionEnabled = bNewState;
        }
        // CD2 0x826F8000; the same body as cCar::TerminatePintleMounts, over this class's three mounts.
        void TerminatePintleMounts(bool bSpawnBlownUp);
        // CD2 0x826F93D8; RuffKing's cHelicopter name. Releases m_pBladePhantom.
        void ReleaseBladePhantom();
        // RuffKing's cHelicopter names: TerminateVFX (0x826F9210) releases the blade-distortion effects and calls the
        // two below; TerminateChopperLights (0x826F7EE8) and TerminateThrusterEffects (0x826F7F88) free their pointers.
        void TerminateVFX();
        void TerminateChopperLights();
        void TerminateThrusterEffects();
        // CD2 inlines this cHelicopter helper into TurnOffLights (0x826F12C0). Its body reads paLight[nCount] (the
        // count, not the loop index): RuffKing's cHelicopter::TurnOffVehicleLights has the same off-by-count read, so
        // it is the original source, not a modelling mistake.
        __forceinline void TurnOffVehicleLights(VFX::cGlobalLight **paLight, unsigned char nCount)
        {
            for (unsigned char i = 0; i < nCount; ++i)
            {
                if (paLight[nCount])
                    paLight[nCount]->SetMode(0);
            }
        }
        // RuffKing's cHelicopter names, called by slot 37 (0x826F2B48) where its Reinitialise calls them:
        // SetupChopperLights (0x826F0A70) starts with TerminateChopperLights as RuffKing's does; SetupPintleMounts is
        // 0x826F1CC0. CD2 expands the other three, which RuffKing has out of line with the same stores.
        void SetupChopperLights();
        void SetupPintleMounts();
        void NukeVFXData()
        {
            for (int i = 0; i < 2; ++i)
            {
                m_apThrusterEffect[i] = 0;
                m_apTurboThrusterEffect[i] = 0;
            }
            for (int i = 0; i < 5; ++i)
                m_apBladeDistortTestEffect[i] = 0;
        }
        void NukeLightArrays()
        {
            m_apSpotLightVFX[0] = 0;
            m_apSpotLightAfterLightVFX[0] = 0;
            for (int i = 0; i < 2; ++i)
                m_apWarningLightVFX[i] = 0;
            m_apTailLightVFX[0] = 0;
        }
        void ResetEngineState()
        {
            SetEngineState(Vehicle::eENG_OFF);
            m_fEngineStateTime = 0.0f;
        }
        // CD2 0x826F2810: reset the deployment (arm/leg) state, then refresh it with UpdateDeployment(1.0f). The name
        // is ours; Burn's cHelicopter analogue calls it ResetArmsAndLegs.
        void ResetDeployment();
        // CD2 0x826F7728 (three callers in this file): clear the five fixed turrets' aim state and reset the three
        // pintle mounts. The name is ours.
        void ResetTurrets();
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
        unsigned char m_unmodelled1950[0x1958 - 0x1950];
        // Names as RuffKing/Burn's cHelicopter (their fields are 0x18B4/0x18B8/0x18BC): TerminateThrusterEffects
        // (0x826F7F88) clears m_fThrusterAmount, m_fTurboThrusterAmount and m_fthrust, in that order.
        float m_fthrust;                                                        // 0x1958
        float m_fThrusterAmount;                                                // 0x195C
        float m_fTurboThrusterAmount;                                           // 0x1960
        unsigned char m_unmodelled1964[0x1A3C - 0x1964];
        // The name is ours: LeaveRenderableState (0x826F5A98) skips the base call while this byte is set.
        bool m_bLeaveRenderableStateGuard;                                      // 0x1A3C
        unsigned char m_unmodelled1A3D[0x1A64 - 0x1A3D];
        // RuffKing's cHelicopter name (its 0x19B4): slot 37 (0x826F2B48) clears it, as RuffKing's Reinitialise does.
        bool m_bBladesDestroyed;                                                // 0x1A64
        unsigned char m_unmodelled1A65[0x1A7D - 0x1A65];
        // The name is ours: slot 37 (0x826F2B48) clears it last.
        bool m_b1A7D;                                                           // 0x1A7D
        unsigned char m_unmodelled1A7E[0x1A8C - 0x1A7E];
        // Names ours. ReplicateFields (0x826F5C58), on an initial packet, sets the five values at 0x1AB0..0x1AC0 from
        // the five below while m_b1AAD is clear, or all five to m_f1A8C while it is set, then calls UpdateDeployment.
        float m_f1A8C;                                                          // 0x1A8C
        float m_f1A90;                                                          // 0x1A90
        float m_f1A94;                                                          // 0x1A94
        float m_f1A98;                                                          // 0x1A98
        float m_f1A9C;                                                          // 0x1A9C
        float m_f1AA0;                                                          // 0x1AA0
        float m_f1AA4;                                                          // 0x1AA4
        // Names ours: ResetDeployment (0x826F2810) resets these five flags and UpdateDeployment reads them.
        bool m_b1AA8;                                                           // 0x1AA8
        bool m_b1AA9;                                                           // 0x1AA9
        bool m_b1AAA;                                                           // 0x1AAA
        bool m_b1AAB;                                                           // 0x1AAB
        bool m_b1AAC;                                                           // 0x1AAC
        // Replicated as field 0x22 (ReplicateInitialFields 0x826F5AE8, ReplicateFields 0x826F5C58). Name ours.
        bool m_b1AAD;                                                           // 0x1AAD
        bool m_b1AAE;                                                           // 0x1AAE
        unsigned char m_unmodelled1AAF[0x1AB0 - 0x1AAF];
        float m_f1AB0;                                                          // 0x1AB0
        float m_f1AB4;                                                          // 0x1AB4
        float m_f1AB8;                                                          // 0x1AB8
        float m_f1ABC;                                                          // 0x1ABC
        float m_f1AC0;                                                          // 0x1AC0
        unsigned char m_unmodelled1AC4[0x1AD0 - 0x1AC4];
        bool m_b1AD0;                                                           // 0x1AD0
        unsigned char m_unmodelled1AD1[0x1AE0 - 0x1AD1];
        // Names ours: ResetTurrets (0x826F7728) clears both.
        bool m_ab1AE0[2];                                                       // 0x1AE0
        unsigned char m_unmodelled1AE2[0x1AF0 - 0x1AE2];
        // Five cFixedVehicleTurrets (0x90 bytes each): ReplicateInitialFields (0x826F5AE8) repeats the body of the
        // turret's ReplicateInitialFields for each, and ReplicateFields (0x826F5C58) calls its ReplicateFields
        // (0x826B7E88) with the matching byte of the array after them. Names ours.
        Vehicle::cFixedVehicleTurret m_aFixedTurrets[5];                        // 0x1AF0
        bool m_abFixedTurretIgnoreReceived[5];                                  // 0x1DC0
        unsigned char m_unmodelled1DC5[0x1DD0 - 0x1DC5];
        // Name as cHelicopter's (RuffKing); RetPintleMount (0x826EDBB0) steps 0x150 bytes. Three: slot 322 (0x826EDB78)
        // tests the first word of each of three, and the destructor (0x826EFB58) frees a string in each of three.
        Vehicle::cPintleMount m_aTurrets[3];                                    // 0x1DD0
        unsigned char m_unmodelled21C0[0x22B8 - 0x21C0];
        // RuffKing's cHelicopter name; TerminateVFX (0x826F9210) releases all five.
        VFX::cParticleEffectInstance *m_apBladeDistortTestEffect[5];            // 0x22B8
        unsigned char m_unmodelled22CC[0x22D0 - 0x22CC];
        // Names as RuffKing/Burn's cHelicopter: TerminateThrusterEffects (0x826F7F88) terminates
        // m_apThrusterEffect[i] then m_apTurboThrusterEffect[i] for i = 0, 1.
        VFX::cParticleEffectInstance *m_apThrusterEffect[2];                    // 0x22D0
        VFX::cParticleEffectInstance *m_apTurboThrusterEffect[2];               // 0x22D8
        unsigned char m_unmodelled22E0[0x22E4 - 0x22E0];
        // Names and order as RuffKing's cHelicopter; TerminateChopperLights (0x826F7EE8) frees them (the afterlight
        // through FreeALRounded, the others through cGlobalLightManager::ReturnLight).
        VFX::cAfterlightRounded *m_apSpotLightAfterLightVFX[1];                 // 0x22E4
        VFX::cGlobalLight *m_apSpotLightVFX[1];                                 // 0x22E8
        VFX::cGlobalLight *m_apWarningLightVFX[2];                              // 0x22EC
        VFX::cGlobalLight *m_apTailLightVFX[1];                                 // 0x22F4
        // RuffKing's cHelicopter name and layout; TurnOnLights (0x826F1248) passes it to cVehicle::TurnOnVehicleLight
        // and TurnOffLights (0x826F12C0) to cVehicle::TurnOffVehicleLights.
        Vehicle::cVehicle::tMarkerInfo m_aTailLightInfo[1];                     // 0x22F8
        bool m_bLightsEnabled;                                                  // 0x22FC
        // Names ours: ResetTurrets (0x826F7728) clears them; vf438 (0x826EF680) adds to the vector they describe.
        float m_f2300;                                                          // 0x2300
        float m_f2304;                                                          // 0x2304
        unsigned char m_unmodelled2308[0x2338 - 0x2308];
        // The name is ours: slot 37 (0x826F2B48) zeroes it after TurnOffLights.
        float m_f2338;                                                          // 0x2338
        unsigned char m_unmodelled233C[0x2340 - 0x233C];
        // RuffKing's cHelicopter names (its 0x1CA4..0x1CA6): SetLegComponentCollisionMask sets the first two and
        // reads the third; RebuildPhysicsForCollisionChanges (0x826F91B0) clears m_bCollisionStateChanged.
        bool m_bLegCollisionEnabled;                                            // 0x2340
        bool m_bCollisionStateChanged;                                          // 0x2341
        bool m_bSpecialCasePreventLegCollision;                                 // 0x2342
        unsigned char m_unmodelled2343[0x2354 - 0x2343];
        // The name is ours: TermForReuse (0x826F28F0) clears it.
        bool m_b2354;                                                           // 0x2354
        unsigned char m_unmodelled2355[0x2360 - 0x2355];

        CD2_LAYOUT_CHECKS(cAgencySquadChopper,
            CD2_SIZE(cAgencySquadChopper, 0x2360)
            CD2_OFFSET(cAgencySquadChopper, m_ExhaustWwiseGameObject, 0x1740)
            CD2_OFFSET(cAgencySquadChopper, m_nPoiCount, 0x17E8)
            CD2_OFFSET(cAgencySquadChopper, m_POI, 0x17F0)
            CD2_OFFSET(cAgencySquadChopper, m_aTurrets, 0x1DD0)
            CD2_OFFSET(cAgencySquadChopper, m_fthrust, 0x1958)
            CD2_OFFSET(cAgencySquadChopper, m_fTurboThrusterAmount, 0x1960)
            CD2_OFFSET(cAgencySquadChopper, m_bLeaveRenderableStateGuard, 0x1A3C)
            CD2_OFFSET(cAgencySquadChopper, m_f1A8C, 0x1A8C)
            CD2_OFFSET(cAgencySquadChopper, m_f1A9C, 0x1A9C)
            CD2_OFFSET(cAgencySquadChopper, m_f1AA4, 0x1AA4)
            CD2_OFFSET(cAgencySquadChopper, m_b1AA8, 0x1AA8)
            CD2_OFFSET(cAgencySquadChopper, m_b1AAD, 0x1AAD)
            CD2_OFFSET(cAgencySquadChopper, m_f1AC0, 0x1AC0)
            CD2_OFFSET(cAgencySquadChopper, m_b1AD0, 0x1AD0)
            CD2_OFFSET(cAgencySquadChopper, m_ab1AE0, 0x1AE0)
            CD2_OFFSET(cAgencySquadChopper, m_aFixedTurrets, 0x1AF0)
            CD2_OFFSET(cAgencySquadChopper, m_abFixedTurretIgnoreReceived, 0x1DC0)
            CD2_OFFSET(cAgencySquadChopper, m_apBladeDistortTestEffect, 0x22B8)
            CD2_OFFSET(cAgencySquadChopper, m_apThrusterEffect, 0x22D0)
            CD2_OFFSET(cAgencySquadChopper, m_apTurboThrusterEffect, 0x22D8)
            CD2_OFFSET(cAgencySquadChopper, m_apSpotLightAfterLightVFX, 0x22E4)
            CD2_OFFSET(cAgencySquadChopper, m_apSpotLightVFX, 0x22E8)
            CD2_OFFSET(cAgencySquadChopper, m_apWarningLightVFX, 0x22EC)
            CD2_OFFSET(cAgencySquadChopper, m_apTailLightVFX, 0x22F4)
            CD2_OFFSET(cAgencySquadChopper, m_aTailLightInfo, 0x22F8)
            CD2_OFFSET(cAgencySquadChopper, m_bLightsEnabled, 0x22FC)
            CD2_OFFSET(cAgencySquadChopper, m_f2300, 0x2300)
            CD2_OFFSET(cAgencySquadChopper, m_bLegCollisionEnabled, 0x2340)
            CD2_OFFSET(cAgencySquadChopper, m_b2354, 0x2354)
            CD2_OFFSET(cAgencySquadChopper, m_bBladesDestroyed, 0x1A64)
            CD2_OFFSET(cAgencySquadChopper, m_b1A7D, 0x1A7D)
            CD2_OFFSET(cAgencySquadChopper, m_f2338, 0x2338)
            CD2_OFFSET(cAgencySquadChopper, m_bCollisionStateChanged, 0x2341))
    };
}

#endif // UNKNOWN_CAGENCYSQUADCHOPPER_H
