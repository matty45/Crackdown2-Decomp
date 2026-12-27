// src/Prop/cVehicleDamageProp.cpp
//
// Class: cVehicleDamageProp (namespace: Prop). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cVehicleDamageProp.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Props/cVehicleDamageProp.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Prop/cVehicleDamageProp.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "gom/proto_registrar.h"
#include "rws/classfactory.h"
#include "Prop/cVehicleDamageProp.h"
#include "GameRenderer/cLODClump.h"
#include "Vehicle/cVehicle.h"
#include <new>
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "fun_runtime/retval.h"

namespace Prop
{
    unsigned int cVehicleDamageProp::ms_nNumInstances;

    cVehicleDamageProp::~cVehicleDamageProp()
    {
        --ms_nNumInstances;
    }

    const Fun_Runtime::cClass &cVehicleDamageProp::RetClass() const
    {
        return *ms_pcVehicleDamagePropClass;
    }

    bool cVehicleDamageProp::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcVehicleDamagePropClass->IsA(c);
    }

    RWS::CAttributeHandler *cVehicleDamageProp::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cVehicleDamagePropPrototype(packet);
    }

    const char *cVehicleDamageProp::RetClassName() const
    {
        return "cVehicleDamageProp";
    }

    Fun_Runtime::cClass &cVehicleDamageProp::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cVehicleDamagePropClass = new Fun_Runtime::cClass(0x14A2A, "cVehicleDamageProp", 0xED0);
        return *cVehicleDamagePropClass;
    }

    const Fun_Runtime::cClass *cVehicleDamageProp::ms_pcVehicleDamagePropClass = &cVehicleDamageProp::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cVehicleDamagePropcPropInheritRegistrar(
        cVehicleDamageProp::StaticCreateClass(), cProp::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cVehicleDamagePropRegistrar(
        "cVehicleDamageProp", cVehicleDamageProp::MakeNew, 0xed0, false);

    RWS::CAttributeHandler *cVehicleDamageProp::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) cVehicleDamageProp(prototype);
        return 0;
    }

    Vehicle::cVehicle *cVehicleDamageProp::RetVehicle()
    {
        Fun_Runtime::cSafeDeletable *pPtr = m_pVehicle.m_pPtr;
        if (pPtr)
            return static_cast<Vehicle::cVehicle *>(pPtr);
        return 0;
    }

    bool cVehicleDamageProp::HandleRenderableResources(GOM::cObjectPrototype *)
    {
        return cGameBase::HandleRenderableResources(m_pVehiclePrototype);
    }

    bool cVehicleDamageProp::HandlePhysicalResources(GOM::cObjectPrototype *)
    {
        return cProp::HandlePhysicalResources(m_pVehiclePrototype);
    }

    Fun_Runtime::RetVal cVehicleDamageProp::Init(GOM::cObjectPrototype *pPrototype)
    {
        Fun_Runtime::RetVal ret = cProp::Init(pPrototype);
        if (m_pClump)
            m_pClump->m_LODType = GameRenderer::cLODClump::LODTYPE_VEHICLE;
        m_nLastValidOwnerID = 0xFFFFFFFF;
        return ret;
    }

    Fun_Runtime::RetVal cVehicleDamageProp::Term()
    {
        m_nFieldEC0 = 0;
        return cProp::Term();
    }

    void cVehicleDamageProp::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        cProp::HandleAttributes(pPrototype);
    }

    void cVehicleDamageProp::PostTickUpdate(float fDeltaTime)
    {
        cProp::PostTickUpdate(fDeltaTime);
    }

    void cVehicleDamageProp::ApplyBlastDamageEffect(Damage::cDamage &Damage, bool bExplosive)
    {
        cProp::ApplyBlastDamageEffect(Damage, bExplosive);
    }

    Fun_Runtime::RetVal cVehicleDamageProp::cVehicleDamagePropPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    // CD2 0x82FF5EE0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cVehicleDamagePropSpawningRegistrar(
        cVehicleDamageProp::StaticCreateClass(), cVehicleDamageProp::SpawnFromPrototype);
}
