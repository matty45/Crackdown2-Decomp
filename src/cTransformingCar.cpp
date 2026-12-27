// src/cTransformingCar.cpp
//
// Class: cTransformingCar (namespace: unknown). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cTransformingCar.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "rws/classfactory.h"
#include "unknown/cTransformingCar.h"
#include "cd2/memory.h"
#include "unknown/cTransformingCarPrototype.h"
#include "unknown/cTransforming.h"
#include "Vehicle/cCar.h"
#include "GameRenderer/cLODClump.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Havok/hkEntity.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cGlobalLightManager.h"
#include "VFX/cGlobalLight.h"
#include <new>

namespace unknown
{
    const Fun_Runtime::cClass *cTransformingCar::ms_pcTransformingCarClass = &cTransformingCar::StaticCreateClass();

    const Fun_Runtime::cClass &cTransformingCar::RetClass() const
    {
        return *ms_pcTransformingCarClass;
    }

    bool cTransformingCar::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcTransformingCarClass->IsA(c);
    }

    Fun_Runtime::cClass &cTransformingCar::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTransformingCarClass = new Fun_Runtime::cClass(0x14, "cTransformingCar", 0x67D0);
        return *cTransformingCarClass;
    }

    // CD2 0x82FE7100 and 0x82FE7168: runtime class inheritance registration under both parents.
    static Fun_Runtime::cInheritanceRegistrar cTransformingCarcCarInheritRegistrar(
        unknown::cTransformingCar::StaticCreateClass(), Vehicle::cCar::StaticCreateClass());

    static Fun_Runtime::cInheritanceRegistrar cTransformingCarcTransformingInheritRegistrar(
        unknown::cTransformingCar::StaticCreateClass(), unknown::cTransforming::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cTransformingCarRegistrar(
        "cTransformingCar", cTransformingCar::MakeNew, 0x67D0, false);

    // CD2 0x82FE7220: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cTransformingCarSpawningRegistrar(
        cTransformingCar::StaticCreateClass(), cTransformingCar::SpawnFromPrototype);

    RWS::CAttributeHandler *cTransformingCar::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cTransformingCarPrototype(packet);
    }

    const char *cTransformingCar::RetClassName() const
    {
        return "cTransformingCar";
    }

    cTransformingCar::~cTransformingCar()
    {
        if (m_pTransformEffectA)
        {
            m_pTransformEffectA->StopEmitters();
            m_pTransformEffectA->SetAsOrphan();
            VFX::g_pParticleEffectManager->TerminateParticleEffect(m_pTransformEffectA);
            m_pTransformEffectA->Release();
            m_pTransformEffectA = 0;
        }
        if (m_pTransformEffectB)
        {
            m_pTransformEffectB->StopEmitters();
            m_pTransformEffectB->SetAsOrphan();
            VFX::g_pParticleEffectManager->TerminateParticleEffect(m_pTransformEffectB);
            m_pTransformEffectB->Release();
            m_pTransformEffectB = 0;
        }
        VFX::cParticleEffectInstance::ParentDeleted(VFX::ParticleEffectParentPtr(this));
    }

    Fun_Runtime::RetVal cTransformingCar::TermForReuse()
    {
        cTransforming::TermForReuse();
        return cCar::TermForReuse();
    }

    Fun_Runtime::RetVal cTransformingCar::Term()
    {
        cCar::Term();
        UnLinkMsg(m_eventId);
        UnRegisterMsg(m_eventId);
        return Ret_OK;
    }

    void cTransformingCar::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        cCar::HandleAttributes(pPrototype);
    }

    void cTransformingCar::LeavePhysicalState()
    {
        cVehicle::LeavePhysicalState();
        if (m_pField66B0)
            vf19();
    }

    void cTransformingCar::vf19()
    {
        if (m_pField66B0)
        {
            if (m_pField66B0->m_world)
                PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removeEntity(m_pField66B0);
            m_pField66B0->removeReference();
            m_pField66B0 = 0;
        }
    }

    bool cTransformingCar::EnterPhysicalState()
    {
        if (!cCar::EnterPhysicalState())
            return false;
        vf489();
        return true;
    }

    void cTransformingCar::GetWorldAABB(hkAabb *pAabb) const
    {
        cCar::GetWorldAABB(pAabb);
    }

    void cTransformingCar::vf339(unsigned char nValue)
    {
        m_b3631 = nValue;
    }

    bool cTransformingCar::vf412()
    {
        bool bResult = vf328() < 4 && (m_VehicleControls.m_bFlag17 & 0x40) != 0;
        return bResult;
    }

    RWS::CAttributeHandler *cTransformingCar::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cTransformingCar;
        return 0;
    }

    float cTransformingCar::RetRampForceMagnitude()
    {
        unsigned char nLevel = vf328();
        return m_pTransformData->m_aFloats[nLevel * 9 + 43];
    }

    float cTransformingCar::RetRampForceSpeedThreshold()
    {
        unsigned char nLevel = vf328();
        return m_pTransformData->m_aFloats[nLevel * 9 + 44];
    }

    bool cTransformingCar::CanHaveAttachedSatchelCharge(const Fun_Runtime::Vec3 &position) const
    {
        // CD2 calls cTransforming slot 13 through the complete object; const_cast keeps the base's const signature.
        return !const_cast<cTransformingCar *>(this)->vf337() &&
            cLandVehicle::CanHaveAttachedSatchelCharge(position);
    }

    PHYSICS::cColData *cTransformingCar::RetCollisionData()
    {
        return m_apColData[m_b3606];
    }

    bool cTransformingCar::IsLightActive(VFX::cGlobalLight *pLight, unsigned char nLightType, unsigned char nIndex)
    {
        if (pLight && pLight->IsDamaged())
            return false;
        if ((m_pTransformData->m_aPartState[(nLightType + 37) * 10 + nIndex]) == -1)
            return false;
        return m_b3600 >= (m_pTransformData->m_aPartState[(nLightType + 37) * 10 + nIndex]);
    }

    bool cTransformingCar::IsExhaustActive(unsigned char nIndex)
    {
        signed char nState = m_pTransformData->m_aExhaustActive[nIndex];
        if (nState == -1)
            return false;
        return m_b3600 >= nState;
    }


    void cTransformingCar::AddVehicleLights()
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

    void cTransformingCar::RemoveVehicleLights()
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

    void cTransformingCar::ResetDamagedLights()
    {
        cLandVehicle::ResetDamagedLights();
        // CD2 0x826AFA80 expands the two loops into sixteen straight-line light resets.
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

    void cTransformingCar::vf16()
    {
        RetVehicleDamageManager()->NotifyDestroyingPhysics();
        if (m_pRigidBody)
            Vehicle::Ext_82BD1588(m_pRigidBody, &m_ColDamageListener);
    }

    Vehicle::cVehicle::tRenderableInfo cTransformingCar::vf492()
    {
        unsigned char nLevel = vf328();
        if (m_pTransformData->m_aLevelParts[nLevel * 9 + 46].m_bFlag)
            return Vehicle::cVehicle::tRenderableInfo(m_pClump, 0x38);
        return Vehicle::cVehicle::tRenderableInfo(m_pClump, 0x72);
    }

    void cTransformingCar::UpdateLightVFX()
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

    unsigned char cTransforming::vf328()
    {
        return m_b3600;
    }

    unsigned char cTransforming::vf329()
    {
        return m_b3601;
    }

    unsigned char cTransforming::vf330()
    {
        return m_b3602;
    }

    float cTransforming::vf331()
    {
        return m_f3608;
    }

    unsigned char cTransforming::vf337()
    {
        return m_b3605;
    }

    Fun_Runtime::RetVal cTransformingCarPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}

namespace Vehicle
{
    // CD2 0x826ABE98: this cVehicle body is folded into cTransformingCar's range (it is slot 384 of the vehicle
    // tables). It is the shared inline cLODClump::SetVisibility(false).
    void cVehicle::Hide()
    {
        m_pClump->SetVisibility(false);
    }
}
