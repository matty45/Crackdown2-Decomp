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
#include "CHARACTER/cCwCharacter.h"
#include "CHARACTER/cCwGoliathCharacterWrapper.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include <new>

namespace CHARACTER
{
    const Fun_Runtime::cClass &cCwGoliathCharacterWrapper::RetClass() const
    {
        return *ms_pcCwGoliathCharacterWrapperClass;
    }

    bool cCwGoliathCharacterWrapper::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCwGoliathCharacterWrapperClass->IsA(c);
    }

    const char *cCwGoliathCharacterWrapper::RetClassName() const
    {
        return "cCwGoliathCharacterWrapper";
    }

    static RWS::CClassFactory::CRegistrar cCwGoliathCharacterWrapperRegistrar(
        "cCwGoliathCharacterWrapper", cCwGoliathCharacterWrapper::MakeNew, 0x34C0, false);

    RWS::CAttributeHandler *cCwGoliathCharacterWrapper::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cCwGoliathCharacterWrapper(pPrototype);
        return 0;
    }

    // CD2 0x82542248: primary slot 347 (CanUpdate); authority always updates, others only when the NGB flag is set.
    bool cCwGoliathCharacterWrapper::CanUpdate()
    {
        if (IsAuthority())
            return true;
        return m_nNGBFlags & 1;
    }

    // CD2 0x82542268: primary slot 62 (IsManagedByActivityManager); true unless the object is authority.
    bool cCwGoliathCharacterWrapper::IsManagedByActivityManager()
    {
        return m_eNetRole != eNR_Authority;
    }

    Fun_Runtime::cClass &cCwGoliathCharacterWrapper::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cCwGoliathCharacterWrapperClass = new Fun_Runtime::cClass(0x674, "cCwGoliathCharacterWrapper", 0x34C0);
        return *cCwGoliathCharacterWrapperClass;
    }

    const Fun_Runtime::cClass *cCwGoliathCharacterWrapper::ms_pcCwGoliathCharacterWrapperClass = &cCwGoliathCharacterWrapper::StaticCreateClass();

    // CD2 0x82FAD2B8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cCwGoliathCharacterWrappercCwCharacterInheritRegistrar(
        CHARACTER::cCwGoliathCharacterWrapper::StaticCreateClass(), CHARACTER::cCwCharacter::StaticCreateClass());

    // CD2 0x82FAD370: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cCwGoliathCharacterWrapperSpawningRegistrar(
        cCwGoliathCharacterWrapper::StaticCreateClass(), cCwGoliathCharacterWrapper::SpawnFromPrototype);

    // CD2 0x82542EB8: the prototype's slot 1 forwards to cCwCharacterPrototype's attribute handler.
    void cCwGoliathCharacterWrapper::cCwGoliathCharacterWrapperPrototype::HandleAttributes(
        const RWS::CAttributePacket &packet)
    {
        cCwCharacter::cCwCharacterPrototype::HandleAttributes(packet);
    }

    // CD2 0x82542EC0: the prototype's slot 5 Init returns Ret_OK.
    Fun_Runtime::RetVal cCwGoliathCharacterWrapper::cCwGoliathCharacterWrapperPrototype::Init(
        const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
