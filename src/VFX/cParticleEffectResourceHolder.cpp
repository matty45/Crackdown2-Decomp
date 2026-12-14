// src/VFX/cParticleEffectResourceHolder.cpp
//
// Class: cParticleEffectResourceHolder (namespace: VFX). Set up automatically: no function is matched yet. The address
// range and the evidence for it are in config/splits.txt; RuffKing's object for it is cParticleEffectResource.obj.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/cParticleEffectResourceHolder.cpp

#include "rws/classfactory.h"
#include "VFX/cParticleEffectResourceHolder.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "VFX/cParticleEffectManager.h"

namespace VFX
{
    // CD2 0x827EEB98. The element is read through the vector's iterator: its inlined pointer is a variable the register
    // allocator colours, so the loop-bottom size() takes CD2's fresh scratch registers (r11 down); operator[] makes the
    // element's base a scratch temporary and shifts them.
    cParticleEffectResourceHolder::~cParticleEffectResourceHolder()
    {
        for (unsigned int i = 0; i < m_vResources.size(); ++i)
            cParticleEffectManager::UnregisterParticleEffectResource(*(m_vResources.begin() + i));
    }

    const Fun_Runtime::cClass &cParticleEffectResourceHolder::RetClass() const
    {
        return *ms_pcParticleEffectResourceHolderClass;
    }

    bool cParticleEffectResourceHolder::IsA(const Fun_Runtime::cClass &testClass) const
    {
        return ms_pcParticleEffectResourceHolderClass->IsA(testClass);
    }

    RWS::CAttributeHandler *cParticleEffectResourceHolder::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cParticleEffectResourceHolder(packet);
    }

    // CD2 0x827EDC28.
    const char *cParticleEffectResourceHolder::RetClassName() const
    {
        return "cParticleEffectResourceHolder";
    }

    // CD2 0x830099C0 (initializer) and 0x83042970 (at-exit destructor).
    Fun_Runtime::cClass &cParticleEffectResourceHolder::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cParticleEffectResourceHolderClass = new Fun_Runtime::cClass(0x1268, "cParticleEffectResourceHolder", 0x90);
        return *cParticleEffectResourceHolderClass;
    }

    const Fun_Runtime::cClass *cParticleEffectResourceHolder::ms_pcParticleEffectResourceHolderClass = &cParticleEffectResourceHolder::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cParticleEffectResourceHoldercNonGameBaseInheritRegistrar(
        cParticleEffectResourceHolder::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cParticleEffectResourceHolderRegistrar(
        "cParticleEffectResourceHolder", cParticleEffectResourceHolder::MakeNew, 0x90, false);
}
