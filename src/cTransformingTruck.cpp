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
#include "Havok/hkRigidBody.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cGlobalLightManager.h"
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

    PHYSICS::cColData *cTransformingTruck::RetCollisionData(int nIndex)
    {
        return m_apColData[nIndex];
    }

    cTransformingTruck::~cTransformingTruck()
    {
        VFX::cParticleEffectInstance::ParentDeleted(VFX::ParticleEffectParentPtr(this));
    }

    void cTransformingTruck::LeavePhysicalState()
    {
        cTruck::LeavePhysicalState();
        if (m_pWedgeRigidBody)
        {
            m_pWedgeRigidBody->removeReference();
            if (m_pWedgeRigidBody->m_world)
                PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removeEntity(m_pWedgeRigidBody);
            m_pWedgeRigidBody = 0;
        }
    }

    Fun_Runtime::RetVal cTransformingTruck::Term()
    {
        cCar::Term();
        UnLinkMsg(m_eventId);
        UnRegisterMsg(m_eventId);
        return Ret_OK;
    }

    void cTransformingTruck::ResetDamagedLights()
    {
        cLandVehicle::ResetDamagedLights();
        // CD2 0x826B37C0 expands the two loops into sixteen straight-line light resets.
        if (m_apLightSetAVFX[0]) m_apLightSetAVFX[0]->ResetDamage();
        if (m_apLightSetAVFX[1]) m_apLightSetAVFX[1]->ResetDamage();
        if (m_apLightSetAVFX[2]) m_apLightSetAVFX[2]->ResetDamage();
        if (m_apLightSetAVFX[3]) m_apLightSetAVFX[3]->ResetDamage();
        if (m_apLightSetAVFX[4]) m_apLightSetAVFX[4]->ResetDamage();
        if (m_apLightSetAVFX[5]) m_apLightSetAVFX[5]->ResetDamage();
        if (m_apLightSetAVFX[6]) m_apLightSetAVFX[6]->ResetDamage();
        if (m_apLightSetAVFX[7]) m_apLightSetAVFX[7]->ResetDamage();
        if (m_apLightSetAVFX[8]) m_apLightSetAVFX[8]->ResetDamage();
        if (m_apLightSetAVFX[9]) m_apLightSetAVFX[9]->ResetDamage();
        if (m_apLightSetBVFX[0]) m_apLightSetBVFX[0]->ResetDamage();
        if (m_apLightSetBVFX[1]) m_apLightSetBVFX[1]->ResetDamage();
        if (m_apLightSetBVFX[2]) m_apLightSetBVFX[2]->ResetDamage();
        if (m_apLightSetBVFX[3]) m_apLightSetBVFX[3]->ResetDamage();
        if (m_apLightSetBVFX[4]) m_apLightSetBVFX[4]->ResetDamage();
        if (m_apLightSetBVFX[5]) m_apLightSetBVFX[5]->ResetDamage();
    }

    void cTransformingTruck::AddVehicleLights()
    {
        cLandVehicle::AddVehicleLights();
        if (VFX::cGlobalLightManager::ms_pSingleton)
        {
            Vehicle::cLandVehicle::cLandVehiclePrototype *pProto =
                static_cast<Vehicle::cLandVehicle::cLandVehiclePrototype *>(m_pPrototype);
            AddVehicleLight(m_apLightSetAVFX, m_aLightSetAInfo, 10, pProto->m_nLightType[0]);
            AddVehicleLight(m_apLightSetBVFX, m_aLightSetBInfo, 6, pProto->m_nLightType[1]);
        }
    }

    void cTransformingTruck::RemoveVehicleLights()
    {
        cLandVehicle::RemoveVehicleLights();
        if (VFX::cGlobalLightManager::ms_pSingleton)
        {
            for (unsigned char i = 0; i < 10; ++i)
                VFX::cGlobalLightManager::ReturnLight(&m_apLightSetAVFX[i]);
            for (unsigned char j = 0; j < 6; ++j)
                VFX::cGlobalLightManager::ReturnLight(&m_apLightSetBVFX[j]);
        }
    }

    void cTransformingTruck::UpdateLightVFX()
    {
        cLandVehicle::UpdateLightVFX();
        if (IsEngineActive() && vf337())
        {
            UpdateVehicleLight(m_apLightSetAVFX, m_aLightSetAInfo, 10);
            UpdateVehicleLight(m_apLightSetBVFX, m_aLightSetBInfo, 6);
            UpdateVehicleLight(m_apTailLightVFX, m_aTailLightInfo, 4);
            UpdateVehicleLight(m_apReverseLightVFX, m_aReverseLightInfo, 4);
            UpdateVehicleLight(m_apBreakLightVFX, m_aBreakLightInfo, 4);
        }
    }

    bool cTransformingTruck::CreateParts(const char **ppNames, unsigned short nCount)
    {
        return vf348(m_pClump, RetCollisionData(), ppNames, nCount);
    }

    Vehicle::cVehicle::tRenderableInfo cTransformingTruck::vf492()
    {
        return Vehicle::cVehicle::tRenderableInfo(m_pClump, 0x28);
    }

    void cTransformingTruck::vf340()
    {
        Vehicle::cTruck::vf340();
    }

    void cTransformingTruck::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        Vehicle::cTruck::HandleAttributes(pPrototype);
    }

    void cTransformingTruck::GetLocalAABB(hkAabb *pAabb) const
    {
        *pAabb = m_localAABB;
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
