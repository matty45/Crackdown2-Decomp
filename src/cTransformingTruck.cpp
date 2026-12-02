// src/cTransformingTruck.cpp
//
// Class: cTransformingTruck (namespace: unknown). Set up automatically: no function is matched yet. The address range
// and the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cTransformingTruck.cpp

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
#include "Vehicle/cTruck.h"
#include "rws/classfactory.h"
#include "unknown/cTransformingTruck.h"
#include "cd2/memory.h"
#include "unknown/cTransformingTruckPrototype.h"
#include "unknown/cTransforming.h"
#include <new>

namespace unknown
{
    const Fun_Runtime::cClass *cTransformingTruck::ms_pcTransformingTruckClass = &cTransformingTruck::StaticCreateClass();

    const Fun_Runtime::cClass &cTransformingTruck::RetClass() const
    {
        return *ms_pcTransformingTruckClass;
    }

    bool cTransformingTruck::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcTransformingTruckClass->IsA(c);
    }

    Fun_Runtime::cClass &cTransformingTruck::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTransformingTruckClass = new Fun_Runtime::cClass(0x15, "cTransformingTruck", 0x69E0);
        return *cTransformingTruckClass;
    }

    static RWS::CClassFactory::CRegistrar cTransformingTruckRegistrar(
        "cTransformingTruck", cTransformingTruck::MakeNew, 0x69E0, false);

    // CD2 0x82FE75D8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cTransformingTruckcTruckInheritRegistrar(
        unknown::cTransformingTruck::StaticCreateClass(), Vehicle::cTruck::StaticCreateClass());

    // CD2 0x82FE7640: runtime class inheritance registration under its second parent.
    static Fun_Runtime::cInheritanceRegistrar cTransformingTruckcTransformingInheritRegistrar(
        unknown::cTransformingTruck::StaticCreateClass(), unknown::cTransforming::StaticCreateClass());

    // CD2 0x82FE76F8: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cTransformingTruckSpawningRegistrar(
        cTransformingTruck::StaticCreateClass(), cTransformingTruck::SpawnFromPrototype);

    const char *cTransformingTruck::RetClassName() const
    {
        return "cTransformingTruck";
    }

    RWS::CAttributeHandler *cTransformingTruck::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cTransformingTruck;
        return 0;
    }

    void cTransformingTruck::vf338()
    {
        cTransforming::vf338();
    }

    float cTransformingTruck::RetRamExplosionSpeedThreshold()
    {
        unsigned char nLevel = vf328();
        return m_pTransformData->m_aFloats[(nLevel + 5) * 9];
    }

    int cTransformingTruck::vf146(int nIndex)
    {
        return m_anField3C[nIndex];
    }

    // Body not modelled yet; this out-of-line definition emits the deleting destructor 0x826B1FC0 and the
    // adjustor thunks that forward to it.
    cTransformingTruck::~cTransformingTruck()
    {
    }

    Fun_Runtime::RetVal cTransformingTruck::Term()
    {
        cCar::Term();
        UnLinkMsg(m_eventId);
        UnRegisterMsg(m_eventId);
        return Ret_OK;
    }

    void cTransformingTruck::vf340()
    {
        Vehicle::cTruck::vf340();
    }

    void cTransformingTruck::Slot13()
    {
        Vehicle::cTruck::Slot13();
    }

    short cTransforming::vf332()
    {
        return m_n3614;
    }

    void cTransforming::vf335(int n)
    {
        m_b3602 = n - 1;
        m_n3614 = 0;
    }

    Fun_Runtime::RetVal cTransformingTruckPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
