// src/cAgencySquadChopper.cpp
//
// Class: cAgencySquadChopper (namespace: unknown). Set up automatically: no function is matched yet. The address range
// and the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cAgencySquadChopper.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "VEHICLE_CONTROL/cHelicopterController.h"
#include "rws/classfactory.h"
#include "unknown/cAgencySquadChopper.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"
#include "Havok/hkShapePhantom.h"
#include "cd2/memory.h"
#include "Sim/cTimeOfDay.h"
#include "Prop/cTurretBase.h"
#include "UI/Map.h"

namespace unknown
{
    const Fun_Runtime::cClass *cAgencySquadChopper::ms_pcAgencySquadChopperClass = &cAgencySquadChopper::StaticCreateClass();

    const Fun_Runtime::cClass &cAgencySquadChopper::RetClass() const
    {
        return *ms_pcAgencySquadChopperClass;
    }

    bool cAgencySquadChopper::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgencySquadChopperClass->IsA(c);
    }

    Fun_Runtime::cClass &cAgencySquadChopper::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAgencySquadChopperClass = new Fun_Runtime::cClass(0x12066, "cAgencySquadChopper", 0x2360);
        return *cAgencySquadChopperClass;
    }

    static RWS::CClassFactory::CRegistrar cAgencySquadChopperRegistrar(
        "cAgencySquadChopper", cAgencySquadChopper::MakeNew, 0x2360, false);

    // CD2 0x82FEBD00: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAgencySquadChoppercVehicleInheritRegistrar(
        unknown::cAgencySquadChopper::StaticCreateClass(), Vehicle::cVehicle::StaticCreateClass());

    // CD2 0x82FEBDB8: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAgencySquadChopperSpawningRegistrar(
        cAgencySquadChopper::StaticCreateClass(), cAgencySquadChopper::SpawnFromPrototype);

    const char *cAgencySquadChopper::RetClassName() const
    {
        return "cAgencySquadChopper";
    }

    RWS::CAttributeHandler *cAgencySquadChopper::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cAgencySquadChopper;
        return 0;
    }

    // CD2 0x826EDB78: true while any of the three pintle mounts holds an attached weapon.
    bool cAgencySquadChopper::vf322()
    {
        for (int i = 0; i < 3; ++i)
        {
            if (m_aTurrets[i].m_pAttachedWeapon)
                return true;
        }
        return false;
    }

    Vehicle::cPintleMount *cAgencySquadChopper::RetPintleMount(unsigned char nIdx)
    {
        return &m_aTurrets[nIdx];
    }

    // CD2 0x826EF708: true when the second vehicle seat's occupant is pObject (0 when there is no second seat).
    bool cAgencySquadChopper::vf437(cNonGameBase *pObject)
    {
        return pObject == ((int)m_VehicleSeats.size() > 1 ? m_VehicleSeats[1]->RetOccupant() : 0);
    }

    cAgencySquadChopper::~cAgencySquadChopper()
    {
        UnLinkMsg(iMsgTODDusk);
        UnLinkMsg(iMsgTODDawn);
    }

    // CD2 0x826F1248: switch the spot, warning and tail lights on once.
    void cAgencySquadChopper::TurnOnLights()
    {
        if (!m_bLightsEnabled)
        {
            TurnOnVehicleLights(&m_apSpotLightVFX[0], 1, Vehicle::eVLT_SpotLight);
            TurnOnVehicleLights(&m_apWarningLightVFX[0], 2, Vehicle::eVLT_WarningLight);
            cVehicle::TurnOnVehicleLight(&m_apTailLightVFX[0], &m_aTailLightInfo[0], 1, Vehicle::eVLT_TailLight);
            m_bLightsEnabled = true;
        }
    }

    // CD2 0x826F12C0: switch the spot, warning and tail lights off (or force it when bForce is set).
    void cAgencySquadChopper::TurnOffLights(bool bForce)
    {
        if (m_bLightsEnabled || bForce)
        {
            TurnOffVehicleLights(m_apSpotLightVFX, 1);
            TurnOffVehicleLights(m_apWarningLightVFX, 2);
            cVehicle::TurnOffVehicleLights(&m_apTailLightVFX[0], &m_aTailLightInfo[0], 1);
            m_bLightsEnabled = false;
        }
    }

    // CD2 0x826F2810: reset the deployment state, then refresh it.
    void cAgencySquadChopper::ResetDeployment()
    {
        m_f1ABC = m_f1A9C;
        m_f1AC0 = m_f1AA4;
        m_b1AAE = false;
        m_b1AAD = true;
        m_b1AD0 = false;
        m_f1AB0 = 0.0f;
        m_b1AAB = false;
        m_f1AB4 = 0.0f;
        m_b1AA8 = true;
        m_f1AB8 = 0.0f;
        m_b1AA9 = false;
        m_b1AAC = true;
        m_bCollisionStateChanged = false;
        m_bLegCollisionEnabled = true;
        m_bSpecialCasePreventLegCollision = false;
        UpdateDeployment(1.0f);
    }

    // CD2 0x826F2870 (slot 6): silence the exhaust, tear down the mounts, lights and VFX, then the base's Term.
    Fun_Runtime::RetVal cAgencySquadChopper::Term()
    {
        m_ExhaustWwiseGameObject.Disable();
        TerminatePintleMounts(false);
        TerminateChopperLights();
        TerminateVFX();
        ReleaseBladePhantom();
        return cVehicle::Term();
    }

    // CD2 0x826F28F0 (slot 39): the same teardown as Term, then drop the object-type registration and the flag.
    Fun_Runtime::RetVal cAgencySquadChopper::TermForReuse()
    {
        m_ExhaustWwiseGameObject.Disable();
        TerminatePintleMounts(false);
        TerminateChopperLights();
        TerminateVFX();
        ReleaseBladePhantom();
        unsigned int objectID = m_nObjectID;
        UI::Map::RemoveMarker(UI::Map::eMarkerType_Vehicle, &objectID);
        m_b2354 = false;
        return cVehicle::TermForReuse();
    }

    // CD2 0x826F2B48 (slot 37): after the base call succeeds, the reset RuffKing's cHelicopter::Reinitialise performs
    // through TurnOffLights(true), then two fields of this class's own.
    Fun_Runtime::RetVal cAgencySquadChopper::Slot37()
    {
        Fun_Runtime::RetVal result = cVehicle::Slot37();
        if (result == Ret_OK)
        {
            m_bBladesDestroyed = false;
            ResetDeployment();
            ResetTurrets();
            NukeVFXData();
            NukeLightArrays();
            SetupChopperLights();
            SetupPintleMounts();
            ResetEngineState();
            TurnOffLights(true);
            m_f2338 = 0.0f;
            m_b1A7D = false;
        }
        return result;
    }

    void cAgencySquadChopper::UpdateCollisionLayer()
    {
        cVehicle::UpdateCollisionLayer();
    }

    void cAgencySquadChopper::LeaveRenderableState()
    {
        if (!m_bLeaveRenderableStateGuard)
            cVehicle::LeaveRenderableState();
    }

    bool cAgencySquadChopper::CheckForReplicationActivation(unsigned int *nRetCode)
    {
        return cVehicle::CheckForReplicationActivation(nRetCode);
    }

    // CD2 0x826F5E68: flag the ownership change and reset the importance, then the base's handling, which LTCG
    // expands here (cNetDynamicBody's copy is 0x82689CE8).
    void cAgencySquadChopper::ProcessDynamicObjectTerm(unsigned char nNodeID, bool bForceDelete)
    {
        m_bFlagForOwnershipChange = true;
        m_nGameImportance = eGI_Default;
        cVehicle::ProcessDynamicObjectTerm(nNodeID, bForceDelete);
    }

    // CD2 0x826F7728: clear the fixed turrets' aim state and reset the three pintle mounts.
    void cAgencySquadChopper::ResetTurrets()
    {
        m_f2300 = 0.0f;
        m_f2304 = 0.0f;
        m_ab1AE0[0] = false;
        m_ab1AE0[1] = false;
        for (int i = 0; i < 5; ++i)
            m_aFixedTurrets[i].Reset();
        for (int i = 0; i < 3; ++i)
        {
            Vehicle::cPintleMount &mount = m_aTurrets[i];
            mount.m_pAttachedWeapon = 0;
            mount.m_pFacePlateProp = 0;
            mount.m_pParent = 0;
            mount.m_pReplicationHost = 0;
            mount.Reset();
        }
    }

    bool cAgencySquadChopper::IsOnGround()
    {
        return cVehicle::IsOnGround();
    }

    // CD2 0x826F7B10: primary slot 341 forwards to cDynamicBody's protected DeleteBodyPhysics.
    void cAgencySquadChopper::vf341()
    {
        cDynamicBody::DeleteBodyPhysics();
    }

    unsigned char cAgencySquadChopper::RetNumPointsOfInterest()
    {
        return m_nPoiCount;
    }

    GOM::cPointOfInterest *cAgencySquadChopper::RetPointOfInterest(int nPoint)
    {
        if (nPoint < m_nPoiCount)
            return &m_POI[nPoint];
        return 0;
    }

    // Byte-identical to cHelicopter's (RuffKing cHelicopter.cpp 0x82B18968, 0x82B189B8); the linker kept this object's
    // copies, which cHelicopter's table (0x820168E8) also holds.
    void cAgencySquadChopper::HandleTryToSwapSeatsInteractionPermissionQuery(
        PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *, bool &bInteractionResult)
    {
        pInteractionData->m_eInteraction = PHYSICS::eDBIT_SWAP_SEATS_FINISHED;
        bInteractionResult = true;
    }

    void cAgencySquadChopper::HanldTryToEjectInteractPermissionQuery(
        PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *, bool &bInteractionResult)
    {
        pInteractionData->m_eInteraction = PHYSICS::eDBIT_EJECT_CHARACTER_FAIL;
        bInteractionResult = false;
    }

    void cAgencySquadChopper::HandleTryToExitInteractPermisiionQuery(
        PHYSICS::cDynamicBodyInteractionData *pInteractionData, cNonGameBase *pNonGameBase, bool &bInteractionResult)
    {
        cVehicle::HandleTryToExitInteractPermisiionQuery(pInteractionData, pNonGameBase, bInteractionResult);
    }

    // CD2 0x826F7B88 (slot 418): a vehicle may be entered only upright, with the doors shut, out of the water and
    // not driven by the AI.
    bool cAgencySquadChopper::IsOkToInteract()
    {
        bool bResult = false;
        if (IsUpRight() && IsDoorAngleOk() && !IsSufficientlyInWater() && !IsDrivenByAI())
            bResult = true;
        return bResult;
    }

    // CD2 0x826F7EE8: release the spotlight (and its afterlight), the two warning lights and the tail light.
    void cAgencySquadChopper::TerminateChopperLights()
    {
        if (m_apSpotLightVFX[0])
        {
            VFX::cGlobalLightManager::ReturnLight(&m_apSpotLightVFX[0]);
            m_apSpotLightVFX[0] = 0;
        }
        if (m_apSpotLightAfterLightVFX[0])
        {
            VFX::FreeALRounded(&m_apSpotLightAfterLightVFX[0]);
            m_apSpotLightAfterLightVFX[0] = 0;
        }
        for (int i = 0; i < 2; ++i)
        {
            if (m_apWarningLightVFX[i])
            {
                VFX::cGlobalLightManager::ReturnLight(&m_apWarningLightVFX[i]);
                m_apWarningLightVFX[i] = 0;
            }
        }
        if (m_apTailLightVFX[0])
        {
            VFX::cGlobalLightManager::ReturnLight(&m_apTailLightVFX[0]);
            m_apTailLightVFX[0] = 0;
        }
    }

    // CD2 0x826F7F88: release the thruster and turbo-thruster effects and clear their amounts.
    void cAgencySquadChopper::TerminateThrusterEffects()
    {
        VFX::cParticleEffectManager *pManager = VFX::g_pParticleEffectManager;
        for (int i = 0; i < 2; ++i)
        {
            if (m_apThrusterEffect[i])
            {
                pManager = pManager->TerminateParticleEffect(m_apThrusterEffect[i]);
                m_apThrusterEffect[i] = 0;
            }
            if (m_apTurboThrusterEffect[i])
            {
                pManager = pManager->TerminateParticleEffect(m_apTurboThrusterEffect[i]);
                m_apTurboThrusterEffect[i] = 0;
            }
        }
        m_fThrusterAmount = 0.0f;
        m_fTurboThrusterAmount = 0.0f;
        m_fthrust = 0.0f;
    }

    // CD2 0x826F8000: tear down and reset the three pintle mounts (cCar's TerminatePintleMounts body).
    void cAgencySquadChopper::TerminatePintleMounts(bool bSpawnBlownUp)
    {
        for (int i = 0; i < 3; ++i)
        {
            Vehicle::cPintleMount &mount = m_aTurrets[i];
            mount.TerminateWeapon(bSpawnBlownUp);
            mount.TerminateFaceplate(bSpawnBlownUp);
            mount.m_pAttachedWeapon = 0;
            mount.m_pFacePlateProp = 0;
            mount.m_pParent = 0;
            mount.m_pReplicationHost = 0;
            mount.Reset();
        }
    }

    // CD2 0x826F8340 (slot 365): RuffKing's cHelicopter::SetVehicleBlownUp, with the pintle mounts torn down where
    // its TerminateWeapons is, and the physics rebuilt unless spawning blown up outside the flagged state.
    void cAgencySquadChopper::SetVehicleBlownUp(bool bState, cGameBase *pInstigator,
        CHARACTER::cCharacterInterface *pAttacker, unsigned char nActivationType, bool bSpawningBlownUp)
    {
        cVehicle::SetVehicleBlownUp(bState, pInstigator, pAttacker, nActivationType, bSpawningBlownUp);
        DestroyBlades();
        TerminateChopperLights();
        TerminatePintleMounts(true);
        SetLegComponentCollisionMask(false);
        if (!bSpawningBlownUp || HasNGBFlags(1))
            RebuildPhysicsForCollisionChanges();
    }

    // CD2 0x826F9210: release the five blade-distortion effects, then the thruster and chopper-light effects.
    void cAgencySquadChopper::TerminateVFX()
    {
        VFX::cParticleEffectManager *pManager = VFX::g_pParticleEffectManager;
        for (int i = 0; i < 5; ++i)
        {
            if (m_apBladeDistortTestEffect[i])
            {
                pManager = pManager->TerminateParticleEffect(m_apBladeDistortTestEffect[i]);
                m_apBladeDistortTestEffect[i] = 0;
            }
        }
        TerminateThrusterEffects();
        TerminateChopperLights();
    }

    void cAgencySquadChopper::RebuildPhysicsForCollisionChanges()
    {
        if (m_bCollisionStateChanged)
        {
            LeavePhysicalState();
            EnterPhysicalState();
            m_bCollisionStateChanged = false;
        }
    }

    // CD2 0x826F93D8: release the blade phantom from the primary physics world.
    void cAgencySquadChopper::ReleaseBladePhantom()
    {
        if (m_pBladePhantom && PHYSICS::cPhysicsUniverse::m_pPrimaryWorld)
        {
            PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removePhantom(m_pBladePhantom);
            m_pBladePhantom->removeReference();
            m_pBladePhantom = 0;
        }
    }

    // CD2 0x826BD6C0: a four-byte tail call to cVehicle's implementation (shared by identical-code folding
    // with cHelicopter's override, which has the same body).
    void cAgencySquadChopper::CalculateLOD(int nNodeID)
    {
        cVehicle::CalculateLOD(nNodeID);
    }

    // CD2 0x8288B600: two instructions, returning this class's replicated-field count.
    unsigned int cAgencySquadChopper::GetMaxReplicatedFields() const
    {
        return 38;
    }

    void cAgencySquadChopper::ReplicateInitialFields()
    {
        UpdateTurretWeaponState(1.0f);
        cVehicle::ReplicateInitialFields();
        for (int i = 0; i < 3; ++i)
        {
            m_aTurrets[i].SetParentGameObject(this);
            m_aTurrets[i].SetReplicationHost(this);
        }
        m_aTurrets[0].ReplicateInitialFields(0x12);
        m_aTurrets[1].ReplicateInitialFields(0x14);
        m_aTurrets[2].ReplicateInitialFields(0x16);
        // The body of cFixedVehicleTurret::ReplicateInitialFields, spelled out: CD2 has it here in the loop, while that
        // function (0x826B7E18) is an ordinary out-of-line one that cAgencyTank and cAgencyATV call. It is not inline in
        // RuffKing, CD2's copy lies in the turret's own object, and LTCG under /Ob1 expands only inline functions.
        for (int i = 0; i < 5; ++i)
        {
            Vehicle::cFixedVehicleTurret &turret = m_aFixedTurrets[i];
            bool bFiring = turret.m_bFiring;
            turret.m_pReplicationHost->_AllocateUInt16(Vehicle::cPintleMount::CalculatePackedOrientation(
                turret.m_fTurretYaw, turret.m_fTurretPitch, -180.0f, 180.0f, turret.m_fMinPitch, turret.m_fMaxPitch),
                turret.m_nReplicationBaseField, sReplicatedField::Normal);
            turret.m_pReplicationHost->_AllocateBool(bFiring, turret.m_nReplicationBaseField + 1,
                sReplicatedField::Normal);
        }
        g_pActiveReplicationClass->_AllocateBool(m_b1AAD, 0x22, sReplicatedField::Normal);
        g_pActiveReplicationClass->_AllocateUInt8(m_nGameImportance, 0x23, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateUInt8(static_cast<unsigned char>(m_eEngineState), 0x24, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateFloat(m_fEngineStateTime, 0x25, sReplicatedField::Normal);
    }

    void cAgencySquadChopper::ReplicateFields()
    {
        cVehicle::ReplicateFields();
        for (int i = 0; i < 3; ++i)
        {
            m_aTurrets[i].SetParentGameObject(this);
            m_aTurrets[i].SetReplicationHost(this);
        }
        m_aTurrets[0].ReplicateFields(0x12);
        m_aTurrets[1].ReplicateFields(0x14);
        m_aTurrets[2].ReplicateFields(0x16);
        for (int i = 0; i < 3; ++i)
            m_aTurrets[i].m_nMountIndex = i;
        for (int i = 0; i < 5; ++i)
            m_aFixedTurrets[i].ReplicateFields(m_abFixedTurretIgnoreReceived[i]);
        bool b1AAD = m_b1AAD;
        bool bGot1AAD = ReplicateBool(&b1AAD, 0x22);
        unsigned char nGameImportance = m_nGameImportance;
        bool bGotGameImportance = ReplicateUInt8(&nGameImportance, 0x23);
        unsigned char nEngineState = static_cast<unsigned char>(m_eEngineState);
        bool bGotEngineState = ReplicateUInt8(&nEngineState, 0x24);
        float fEngineStateTime = m_fEngineStateTime;
        bool bGotEngineStateTime = ReplicateFloat(&fEngineStateTime, 0x25);
        if (m_iReadWrite == 199)
        {
            if (bGotGameImportance)
                m_nGameImportance = nGameImportance;
            bool bInitialPacket = !m_InitOrUpdate;
            if (bGot1AAD)
                m_b1AAD = b1AAD;
            if (bInitialPacket)
            {
                if (!m_b1AAD)
                {
                    m_f1AB0 = m_f1A90;
                    m_f1AB4 = m_f1A94;
                    m_f1AB8 = m_f1A98;
                    m_f1AC0 = m_f1AA4;
                    m_f1ABC = m_f1AA0;
                }
                else
                {
                    m_f1AB0 = m_f1A8C;
                    m_f1AB4 = m_f1A8C;
                    m_f1AB8 = m_f1A8C;
                    m_f1AC0 = m_f1A8C;
                    m_f1ABC = m_f1A8C;
                }
                UpdateDeployment(0.0f);
            }
            if (bGotEngineState)
                SetEngineState(static_cast<Vehicle::etEngineStatus>(nEngineState));
            if (bGotEngineStateTime)
                m_fEngineStateTime = fEngineStateTime;
        }
    }

    void cAgencySquadChopper::HandleEvents(RWS::CMsg &msg)
    {
        if (msg.Id == iMsgTODDusk)
        {
            if (RetDriver() && RetDriver()->IsAlive())
                TurnOnLights();
        }
        else if (msg.Id == iMsgTODDawn)
        {
            if (RetDriver() && RetDriver()->IsAlive())
                TurnOffLights(false);
        }
    }
}
