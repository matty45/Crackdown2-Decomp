// src/Vehicle/Agency/cAgencySports.cpp
//
// Class: cAgencySports (namespace: Vehicle). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cAgencySports.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Vehicle/Agency/cAgencySports.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Vehicle/Agency/cAgencySports.cpp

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
#include "rws/classfactory.h"
#include "Vehicle/cAgencySports.h"
#include "cd2/memory.h"
#include <new>
#include "Vehicle/cAgencySportsPrototype.h"

namespace Vehicle
{
    const Fun_Runtime::cClass *cAgencySports::ms_pcAgencySportsClass = &cAgencySports::StaticCreateClass();

    Fun_Runtime::cClass &cAgencySports::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAgencySportsClass = new Fun_Runtime::cClass(0x12061, "cAgencySports", 0x30C0);
        return *cAgencySportsClass;
    }

    // CD2 0x82FEB8C8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAgencySportscAgencyCarInheritRegistrar(
        cAgencySports::StaticCreateClass(), cAgencyCar::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cAgencySportsRegistrar(
        "cAgencySports", cAgencySports::MakeNew, 0x30C0, false);

    // CD2 0x82FEB980: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAgencySportsSpawningRegistrar(
        cAgencySports::StaticCreateClass(), cAgencySports::SpawnFromPrototype);

    RWS::CAttributeHandler *cAgencySports::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAgencySportsPrototype(packet);
    }

    const char *cAgencySports::RetClassName() const
    {
        return "cAgencySports";
    }

    RWS::CAttributeHandler *cAgencySports::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cAgencySports;
        return 0;
    }

    cAgencySports::cAgencySports() : m_fCurretCombatCooldownTimer(0.0f)
    {
    }

    // RuffKing's LeavePhysicalState (0x82B69AF0): remove the wedge, then the car's.
    void cAgencySports::PostTickUpdate(float fDeltaTime)
    {
        Vehicle::cCar::PostTickUpdate(fDeltaTime);
    }

    void cAgencySports::LeavePhysicalState()
    {
        m_Wedge.RemoveWedge();
        cVehicle::LeavePhysicalState();
    }

    Fun_Runtime::RetVal cAgencySports::TermForReuse()
    {
        m_Wedge.RemoveWedge();
        m_fCurretCombatCooldownTimer = 0.0f;
        return cCar::TermForReuse();
    }

    void cAgencySports::ActionUpdate(float fDeltaTime)
    {
        m_Wedge.Update(this, fDeltaTime);
    }

    const Fun_Runtime::cClass &cAgencySports::RetClass() const
    {
        return *ms_pcAgencySportsClass;
    }

    bool cAgencySports::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgencySportsClass->IsA(c);
    }

    Fun_Runtime::RetVal cAgencySportsPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
