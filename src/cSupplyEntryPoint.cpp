// src/cSupplyEntryPoint.cpp
//
// Class: cSupplyEntryPoint (namespace: unknown). Set up automatically: no function is matched yet. The address range
// and the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cSupplyEntryPoint.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/retval.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/game_base.h"
#include "rws/classfactory.h"
#include "unknown/cSupplyEntryPoint.h"
#include "cd2/memory.h"
#include "rw/rwmem.h"
#include "VFX/cParticleEffectManager.h"

namespace unknown
{
    const Fun_Runtime::cClass *cSupplyEntryPoint::ms_pcSupplyEntryPointClass = &cSupplyEntryPoint::StaticCreateClass();

    Fun_Runtime::cClass &cSupplyEntryPoint::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cSupplyEntryPointClass = new Fun_Runtime::cClass(0x101F, "cSupplyEntryPoint", 0x140);
        return *cSupplyEntryPointClass;
    }

    static RWS::CClassFactory::CRegistrar cSupplyEntryPointRegistrar(
        "cSupplyEntryPoint", cSupplyEntryPoint::MakeNew, 0x140, false);

    // CD2 0x82FF94E0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cSupplyEntryPointcGameBaseInheritRegistrar(
        unknown::cSupplyEntryPoint::StaticCreateClass(), cGameBase::StaticCreateClass());

    // CD2 0x82FF9598: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cSupplyEntryPointSpawningRegistrar(
        cSupplyEntryPoint::StaticCreateClass(), cSupplyEntryPoint::SpawnFromPrototype);

    bool cSupplyEntryPoint::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcSupplyEntryPointClass->IsA(c);
    }

    // CD2 0x8273FB08: allocate the 0xF0-byte prototype and inline its constructor over the packet.
    RWS::CAttributeHandler *cSupplyEntryPoint::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cSupplyEntryPointPrototype(packet);
    }

    const char *cSupplyEntryPoint::RetClassName() const
    {
        return "cSupplyEntryPoint";
    }

    // CD2 0x8273FC88: slot 145 returns the prototype's byte at 0xE1.
    unsigned char cSupplyEntryPoint::RetPrototypeStateFlag() const
    {
        return static_cast<cSupplyEntryPointPrototype *>(m_pPrototype)->m_bPrototypeStateFlag;
    }

    // CD2 0x8273FFF8: slot 144 clears the byte at 0x138.
    void cSupplyEntryPoint::ClearStateFlag()
    {
        m_bStateFlag = 0;
    }

    const Fun_Runtime::cClass &cSupplyEntryPoint::RetClass() const
    {
        return *ms_pcSupplyEntryPointClass;
    }

    // CD2 0x82740710: slot 1 of the prototype table 0x82142248. The base handler runs first, then the packet's
    // cSupplyEntryPoint commands are read. Command 2 falls through into command 3, as CD2 has no break there.
    void cSupplyEntryPoint::cSupplyEntryPointPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cGameBasePrototype::HandleAttributes(packet);
        for (RWS::CAttributeCommandIterator it(packet, "cSupplyEntryPoint"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
                m_bE0 = rwSwap32(it->GetAs_UInt32()) != 0;
                break;
            case 1:
                m_bPrototypeStateFlag = rwSwap32(it->GetAs_UInt32()) != 0;
                break;
            case 2:
                m_nE4 = VFX::g_pParticleEffectManager->RetEffectId(it->GetAs_char_ptr());
                // falls through
            case 3:
                m_bE2 = (unsigned char)(it->GetAs_UInt32() >> 24) - 1;
                break;
            }
        }
    }

    Fun_Runtime::RetVal cSupplyEntryPoint::cSupplyEntryPointPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}

