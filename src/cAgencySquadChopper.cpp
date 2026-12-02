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

    // WIP: CD2's destructor is 0x826EFB58; this body is not yet recovered. It exists so the class's vtable,
    // deleting destructor and adjustor thunks are emitted in their CD2 slots.
    cAgencySquadChopper::~cAgencySquadChopper()
    {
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

    // CD2 0x826F5E68: reset the ownership/importance state, or forward a forced term to cNetDynamicBody's copy.
    void cAgencySquadChopper::ProcessDynamicObjectTerm(unsigned char nNodeID, bool bForceDelete)
    {
        m_bFlagForOwnershipChange = true;
        m_nGameImportance = eGI_Default;
        if (bForceDelete)
        {
            PHYSICS::cNetDynamicBody::ProcessDynamicObjectTerm(nNodeID, bForceDelete);
            return;
        }
        m_bFlagForOwnershipChange = true;
        m_bProxyOwnerShipLockedStatus = false;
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

    void cAgencySquadChopper::ReenterPhysicalState()
    {
        if (m_bReenterPhysicalState)
        {
            LeavePhysicalState();
            EnterPhysicalState();
            m_bReenterPhysicalState = false;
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

    // WIP: CD2 0x826F5AE8 also resets the chopper's turrets and replicates its own fields after the vehicle base.
    // Those members (the three pintle mounts, five 0x90-byte turret blocks and the fields at 0x159D/0xFB66) are not
    // modelled yet, so only the base call is recovered here.
    void cAgencySquadChopper::ReplicateInitialFields()
    {
        cVehicle::ReplicateInitialFields();
    }

    // WIP: CD2 0x826F5C58 replicates the chopper's own fields and pintle mounts after the vehicle base (see above).
    void cAgencySquadChopper::ReplicateFields()
    {
        cVehicle::ReplicateFields();
    }

    // WIP: CD2 0x826EFC90 handles two chopper event IDs and does not call the vehicle base; those event IDs and the
    // seat/character paths they reach are not modelled yet.
    void cAgencySquadChopper::HandleEvents(RWS::CMsg &msg)
    {
        cVehicle::HandleEvents(msg);
    }
}
