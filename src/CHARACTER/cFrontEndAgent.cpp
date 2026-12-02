// src/CHARACTER/cFrontEndAgent.cpp
//
// Class: cFrontEndAgent (namespace: CHARACTER). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is FrontEndAgent.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/UI/Screens/FrontEnd/FrontEndAgent.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/CHARACTER/cFrontEndAgent.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "CHARACTER/cCwTransCharacter.h"
#include "rws/classfactory.h"
#include "CHARACTER/cFrontEndAgent.h"
#include "cd2/memory.h"
#include "fun_runtime/retval.h"
#include <new>

namespace CHARACTER
{
    const Fun_Runtime::cClass *cFrontEndAgent::ms_pcFrontEndAgentClass = &cFrontEndAgent::StaticCreateClass();

    RWS::CAttributeHandler *cFrontEndAgent::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cFrontEndAgent(pPrototype);
        return 0;
    }

    Fun_Runtime::cClass &cFrontEndAgent::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cFrontEndAgentClass = new Fun_Runtime::cClass(0x67D, "cFrontEndAgent", 0x3EC0);
        return *cFrontEndAgentClass;
    }

    static RWS::CClassFactory::CRegistrar cFrontEndAgentRegistrar(
        "cFrontEndAgent", cFrontEndAgent::MakeNew, 0x3EC0, false);

    // CD2 0x83022DD0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cFrontEndAgentcCwTransCharacterInheritRegistrar(
        CHARACTER::cFrontEndAgent::StaticCreateClass(), CHARACTER::cCwTransCharacter::StaticCreateClass());

    // CD2 0x83022E88: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cFrontEndAgentSpawningRegistrar(
        cFrontEndAgent::StaticCreateClass(), cFrontEndAgent::SpawnFromPrototype);

    RWS::CAttributeHandler *cFrontEndAgent::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cFrontEndAgentPrototype(packet);
    }

    const char *cFrontEndAgent::RetClassName() const
    {
        return "cFrontEndAgent";
    }

    const Fun_Runtime::cClass &cFrontEndAgent::RetClass() const
    {
        return *ms_pcFrontEndAgentClass;
    }

    bool cFrontEndAgent::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcFrontEndAgentClass->IsA(c);
    }

    Fun_Runtime::RetVal cFrontEndAgent::cFrontEndAgentPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    bool cFrontEndAgent::HandleRenderableResources(GOM::cObjectPrototype *pPrototype)
    {
        return cCwTransCharacter::HandleRenderableResources(pPrototype);
    }
}
