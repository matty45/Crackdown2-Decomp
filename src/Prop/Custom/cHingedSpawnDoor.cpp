// src/Prop/Custom/cHingedSpawnDoor.cpp
//
// Class: cHingedSpawnDoor (namespace: Prop). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cHingedSpawnDoor.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Props/Custom/cHingedSpawnDoor.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Prop/Custom/cHingedSpawnDoor.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Prop/cHingedProp.h"
#include <new>
#include "rws/classfactory.h"
#include "Prop/cHingedSpawnDoor.h"
#include "AI/cPathObject.h"
#include "AI/cDynamicObstacle.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/retval.h"

namespace Prop
{
    const Fun_Runtime::cClass &cHingedSpawnDoor::RetClass() const
    {
        return *ms_pcHingedSpawnDoorClass;
    }

    bool cHingedSpawnDoor::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHingedSpawnDoorClass->IsA(c);
    }

    RWS::CAttributeHandler *cHingedSpawnDoor::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHingedSpawnDoorPrototype(packet);
    }

    const char *cHingedSpawnDoor::RetClassName() const
    {
        return "cHingedSpawnDoor";
    }

    Fun_Runtime::cClass &cHingedSpawnDoor::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cHingedSpawnDoorClass = new Fun_Runtime::cClass(0x13880, "cHingedSpawnDoor", 0xEE0);
        return *cHingedSpawnDoorClass;
    }
}

// CD2 0x82744BE8: the script-method registrar. The single virtual query is registered
// through its compiler-generated vcall thunk (0x827450B0, folded with the sibling props).
namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<Prop::cHingedSpawnDoor>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("IsInSpawnDoorState", &Prop::cHingedSpawnDoor::IsInSpawnDoorState));
    }
}

namespace Prop
{
    const Fun_Runtime::cClass *cHingedSpawnDoor::ms_pcHingedSpawnDoorClass = &cHingedSpawnDoor::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cHingedSpawnDoorRegistrar(
        "cHingedSpawnDoor", cHingedSpawnDoor::MakeNew, 0xEE0, false);

    RWS::CAttributeHandler *cHingedSpawnDoor::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) cHingedSpawnDoor(prototype);
        return 0;
    }

    // CD2 0x82FFB2D8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cHingedSpawnDoorcHingedPropInheritRegistrar(
        Prop::cHingedSpawnDoor::StaticCreateClass(), Prop::cHingedProp::StaticCreateClass());

    // CD2 0x82FFB390: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cHingedSpawnDoorSpawningRegistrar(
        cHingedSpawnDoor::StaticCreateClass(), cHingedSpawnDoor::SpawnFromPrototype);

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cHingedSpawnDoor> cHingedSpawnDoorScriptRegistrar(
        "cHingedSpawnDoor", "cHingedProp");

    const Fun_Runtime::cScriptTypeRegistration *cHingedSpawnDoor::RetScriptTypeRegistration() const
    {
        return &cHingedSpawnDoorScriptRegistrar;
    }

    cHingedSpawnDoor::cHingedSpawnDoor(GOM::cObjectPrototype *pPrototype) : cHingedProp(pPrototype)
    {
        m_bIsDynamicObs = false;
    }

    cHingedSpawnDoor::~cHingedSpawnDoor()
    {
    }

    inline Fun_Runtime::State *cHingedSpawnDoor::StaticRetSTATE_SpawnDoor()
    {
        static STATE_SpawnDoor s_State;
        return &s_State;
    }

    Fun_Runtime::State *cHingedSpawnDoor::RetSTATE_SpawnDoor() const
    {
        return StaticRetSTATE_SpawnDoor();
    }

    Fun_Runtime::State *cHingedSpawnDoor::RetSTATE_SpawnDoor()
    {
        return StaticRetSTATE_SpawnDoor();
    }

    void cHingedSpawnDoor::GoToInitialState()
    {
        if (RetPropPrototype()->m_nMotionType == eMT_DYNAMIC)
            GoToBrokenOffState();
        else
            GoToSpawnDoorState();
    }

    bool cHingedSpawnDoor::IsAIEntityOwner(Kaim::CEntity *pEntity)
    {
        if (pEntity == static_cast<Kaim::CEntity *>(m_pPathObject))
            return true;
        return pEntity == static_cast<Kaim::CEntity *>(m_pDynamicObstacle);
    }

    Fun_Runtime::RetVal cHingedSpawnDoor::cHingedSpawnDoorPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    void cHingedSpawnDoor::STATE_SpawnDoor::LeavePhysicalState(Fun_Runtime::cStateMachine *pSM)
    {
        cHingedSpawnDoor *pDoor = static_cast<cHingedSpawnDoor *>(pSM);
        pDoor->DestroyPathObject();
        pDoor->DestroyConstraint();
    }
}
