// src/cCwTransCharacterWrapper.cpp
//
// Class: cCwTransCharacterWrapper (namespace: unknown). Set up automatically: no function is matched yet. The address
// range and the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cCwTransCharacterWrapper.cpp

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
#include "CHARACTER/cCwTransCharacterWrapper.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "CHARACTER/cCwTransCharacterWrapperPrototype.h"
#include "fun_runtime/retval.h"
#include <new>

namespace CHARACTER
{
    // CD2 0x8227B6E0 (order-list region, outside the scaffolded ranges) holds the real body; this
    // out-of-line definition emits the deleting destructor and its adjustor thunks that CD2 has in
    // this object. Body remains a stand-in until 0x8227B6E0 is scaffolded.
    cCwTransCharacterWrapper::~cCwTransCharacterWrapper()
    {
    }

    // CD2 0x82FAC1A0 registers the prototype factory 0x8253ED68 for this 0x5B40-byte character.
    static RWS::CClassFactory::CRegistrar cCwTransCharacterWrapperRegistrar(
        "cCwTransCharacterWrapper", cCwTransCharacterWrapper::MakeNew, 0x5B40, false);

    const Fun_Runtime::cClass &cCwTransCharacterWrapper::RetClass() const
    {
        return *ms_pcCwTransCharacterWrapperClass;
    }

    bool cCwTransCharacterWrapper::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCwTransCharacterWrapperClass->IsA(c);
    }

    RWS::CAttributeHandler *cCwTransCharacterWrapper::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cCwTransCharacterWrapper(pPrototype);
        return 0;
    }

    Fun_Runtime::cClass &cCwTransCharacterWrapper::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cCwTransCharacterWrapperClass = new Fun_Runtime::cClass(0x672, "cCwTransCharacterWrapper", 0x5B40);
        return *cCwTransCharacterWrapperClass;
    }

    const Fun_Runtime::cClass *cCwTransCharacterWrapper::ms_pcCwTransCharacterWrapperClass = &cCwTransCharacterWrapper::StaticCreateClass();

    // CD2 0x82FAC138: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cCwTransCharacterWrappercCwTransCharacterInheritRegistrar(
        CHARACTER::cCwTransCharacterWrapper::StaticCreateClass(), CHARACTER::cCwTransCharacter::StaticCreateClass());

    // CD2 0x82FAC1F0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cCwTransCharacterWrapperSpawningRegistrar(
        cCwTransCharacterWrapper::StaticCreateClass(), cCwTransCharacterWrapper::SpawnFromPrototype);

    RWS::CAttributeHandler *cCwTransCharacterWrapper::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cCwTransCharacterWrapperPrototype(packet);
    }

    const char *cCwTransCharacterWrapper::RetClassName() const
    {
        return "cCwTransCharacterWrapper";
    }

    void cCwTransCharacterWrapperPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cCwTransCharacter::cCwTransCharacterPrototype::HandleAttributes(packet);
    }

    Fun_Runtime::RetVal cCwTransCharacterWrapperPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
