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
#include "Prop/cSlidingDoor.h"
#include "unknown/cAgencyGarageDoor.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include <new>

namespace unknown
{
    const Fun_Runtime::cClass &cAgencyGarageDoor::RetClass() const
    {
        return *ms_pcAgencyGarageDoorClass;
    }

    bool cAgencyGarageDoor::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgencyGarageDoorClass->IsA(c);
    }

    RWS::CAttributeHandler *cAgencyGarageDoor::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAgencyGarageDoorPrototype(packet);
    }

    const char *cAgencyGarageDoor::RetClassName() const
    {
        return "cAgencyGarageDoor";
    }

    static RWS::CClassFactory::CRegistrar cAgencyGarageDoorRegistrar(
        "cAgencyGarageDoor", cAgencyGarageDoor::MakeNew, 0xF30, false);

    RWS::CAttributeHandler *cAgencyGarageDoor::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cAgencyGarageDoor(pPrototype);
        return 0;
    }

    Fun_Runtime::cClass &cAgencyGarageDoor::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAgencyGarageDoorClass = new Fun_Runtime::cClass(0x1023, "cAgencyGarageDoor", 0xF30);
        return *cAgencyGarageDoorClass;
    }

    cAgencyGarageDoor *cAgencyGarageDoor::ms_pInstance;
    bool cAgencyGarageDoor::ms_bUnknown;

    // CD2 stores the first three fields before the instance pointer and the others after it.
    cAgencyGarageDoor::cAgencyGarageDoor(GOM::cObjectPrototype *pPrototype)
        : cSlidingDoor(pPrototype), m_pParticleEffect(0), m_fUnknownF10(0.0f), m_fUnknownF14(0.0f)
    {
        ms_pInstance = this;
        m_fUnknownF18 = 0.0f;
        m_nUnknownF00 = 0;
        m_fUnknownF24 = 0.0f;
        m_bUnknownF21 = false;
        ms_bUnknown = false;
    }

    cAgencyGarageDoor::~cAgencyGarageDoor()
    {
        ms_bUnknown = false;
        ms_pInstance = 0;
    }

    void cAgencyGarageDoor::vf158()
    {
        if (m_nUnknownF00 == 3)
            m_nUnknownF00 = 2;
    }

    void cAgencyGarageDoor::LeaveRenderableState()
    {
        cSlidingDoor::LeaveRenderableState();
        if (m_pParticleEffect)
        {
            m_pParticleEffect->StopEmitters();
            m_pParticleEffect->SetAsOrphan();
            m_pParticleEffect->Release();
            m_pParticleEffect = 0;
        }
    }

    const Fun_Runtime::cClass *cAgencyGarageDoor::ms_pcAgencyGarageDoorClass = &cAgencyGarageDoor::StaticCreateClass();

    // CD2 0x82FF67B0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAgencyGarageDoorcSlidingDoorInheritRegistrar(
        unknown::cAgencyGarageDoor::StaticCreateClass(), Prop::cSlidingDoor::StaticCreateClass());

    // CD2 0x82FF6868: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAgencyGarageDoorSpawningRegistrar(
        cAgencyGarageDoor::StaticCreateClass(), cAgencyGarageDoor::SpawnFromPrototype);

    Fun_Runtime::RetVal cAgencyGarageDoor::cAgencyGarageDoorPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    // CD2 0x82735B48: the element loop of a vector of safe pointers. Descriptive name ours.
    void DestroySafePointers(Fun_Runtime::cSafeDeletablePointerBase *first, Fun_Runtime::cSafeDeletablePointerBase *last)
    {
        Fun_Runtime::cSafeDeletablePointerBase *pEnd = last;
        Fun_Runtime::cSafeDeletablePointerBase *pIt = first;
        for (; pIt != pEnd; ++pIt)
            pIt->~cSafeDeletablePointerBase();
    }
}
