// The shared cProp hierarchy now reproduces the inherited vptr stores exactly.
// src/Prop/Constrained/cMovingPlatform.cpp
//
// Class: cMovingPlatform (namespace: Prop). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cMovingPlatform.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Props/Constrained/cMovingPlatform.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Prop/Constrained/cMovingPlatform.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "fun_runtime/retval.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Prop/cProp.h"
#include <new>
#include "rws/classfactory.h"
#include "Prop/cMovingPlatform.h"
#include "rws/logic.h"
#include "Havok/hkRigidBody.h"
#include "cd2/memory.h"

namespace Prop
{
    // The derived class has no cleanup; cProp's missing secondary bases still prevent
    // the destructor body from matching, independently of its deleting wrapper.
    cMovingPlatform::~cMovingPlatform()
    {
    }

    const Fun_Runtime::cClass &cMovingPlatform::RetClass() const
    {
        return *ms_pcMovingPlatformClass;
    }

    bool cMovingPlatform::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcMovingPlatformClass->IsA(c);
    }

    const char *cMovingPlatform::RetClassName() const
    {
        return "cMovingPlatform";
    }

    Fun_Runtime::RetVal cMovingPlatform::Init(GOM::cObjectPrototype *pPrototype)
    {
        LinkMsg(RWS::iMsgRunningTick, 0, 0x8001);
        return cProp::Init(pPrototype);
    }

    Fun_Runtime::RetVal cMovingPlatform::Term()
    {
        UnLinkMsg(RWS::iMsgRunningTick);
        return cProp::Term();
    }

    void cMovingPlatform::TickUpdate(float fDeltaTime)
    {
        cProp::TickUpdate(fDeltaTime);
    }

    bool cMovingPlatform::EnterPhysicalState()
    {
        bool entered = cProp::EnterPhysicalState();
        if (entered)
            Ret_pRB()->setMotionType(hkMotion::MOTION_KEYFRAMED, 1, 0);
        return entered;
    }

    void cMovingPlatform::LeavePhysicalState()
    {
        cProp::LeavePhysicalState();
    }

    Fun_Runtime::cClass &cMovingPlatform::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cMovingPlatformClass = new Fun_Runtime::cClass(0x1020, "cMovingPlatform", 0xE40);
        return *cMovingPlatformClass;
    }

    const Fun_Runtime::cClass *cMovingPlatform::ms_pcMovingPlatformClass = &cMovingPlatform::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cMovingPlatformRegistrar(
        "cMovingPlatform", cMovingPlatform::MakeNew, 0xE40, false);

    RWS::CAttributeHandler *cMovingPlatform::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) cMovingPlatform(prototype);
        return 0;
    }

    // CD2 0x82FF7A50: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cMovingPlatformcPropInheritRegistrar(
        Prop::cMovingPlatform::StaticCreateClass(), Prop::cProp::StaticCreateClass());

    // CD2 0x82FF7B08: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cMovingPlatformSpawningRegistrar(
        cMovingPlatform::StaticCreateClass(), cMovingPlatform::SpawnFromPrototype);

    Fun_Runtime::RetVal cMovingPlatform::cMovingPlatformPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
