// src/Equip/Gadget/cPortableLaunchPad.cpp
//
// Class: cPortableLaunchPad (namespace: Equip). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cPortableLaunchPad.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Gadget/cPortableLaunchPad.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Gadget/cPortableLaunchPad.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "fun_runtime/retval.h"
#include "Equip/cCWSatchelCharge.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/proto_registrar.h"
#include "rws/classfactory.h"
#include "Equip/cPortableLaunchPad.h"
#include "cd2/memory.h"
#include "CHARACTER/cCharacter.h"

namespace Equip
{
    const Fun_Runtime::cClass *cPortableLaunchPad::ms_pcPortableLaunchPadClass = &cPortableLaunchPad::StaticCreateClass();

    const Fun_Runtime::cClass &cPortableLaunchPad::RetClass() const
    {
        return *ms_pcPortableLaunchPadClass;
    }

    bool cPortableLaunchPad::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPortableLaunchPadClass->IsA(c);
    }

    Fun_Runtime::cClass &cPortableLaunchPad::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cPortableLaunchPadClass = new Fun_Runtime::cClass(0x27412, "cPortableLaunchPad", 0xCA0);
        return *cPortableLaunchPadClass;
    }

    static RWS::CClassFactory::CRegistrar cPortableLaunchPadRegistrar(
        "cPortableLaunchPad", cPortableLaunchPad::MakeNew, 0xCA0, false);

    // CD2 0x82FCCEA0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cPortableLaunchPadSpawningRegistrar(
        cPortableLaunchPad::StaticCreateClass(), cPortableLaunchPad::SpawnFromPrototype);

    // CD2 0x82FCCDE8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cPortableLaunchPadcCWSatchelChargeInheritRegistrar(
        Equip::cPortableLaunchPad::StaticCreateClass(), Equip::cCWSatchelCharge::StaticCreateClass());

    RWS::CAttributeHandler *cPortableLaunchPad::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cJumpPadPrototype(packet);
    }

    const char *cPortableLaunchPad::RetClassName() const
    {
        return "cPortableLaunchPad";
    }

    cPortableLaunchPad::cPortableLaunchPad()
        : cCWSatchelCharge(), m_nReplicatedTargetID(0x3FFFFF)
    {
    }

    RWS::CAttributeHandler *cPortableLaunchPad::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cPortableLaunchPad;
        return 0;
    }

    void cPortableLaunchPad::Launched(cGameBase *pAttacker)
    {
        if (!pAttacker)
            pAttacker = m_pCharacterLauncher;
        if (pAttacker)
            cExplosiveGrenade::Launched(pAttacker);
    }

    Fun_Runtime::RetVal cPortableLaunchPad::cJumpPadPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    void cPortableLaunchPad::cJumpPadPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cCWSatchelChargePrototype::HandleAttributes(packet);
    }
}
