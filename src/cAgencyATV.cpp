// src/cAgencyATV.cpp
//
// Class: cAgencyATV (namespace: unknown). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cAgencyATV.cpp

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
#include "unknown/cAgencyATV.h"
#include "cd2/memory.h"
#include "unknown/cAgencyATVPrototype.h"
#include "Vehicle/cAgencyCar.h"
#include "Vehicle/cVehicleWeaponProfile.h"
#include "VFX/cParticleEffectManager.h"
#include "fun_runtime/inheritance_registrar.h"

namespace unknown
{
    const Fun_Runtime::cClass *cAgencyATV::ms_pcAgencyATVClass = &cAgencyATV::StaticCreateClass();

    Fun_Runtime::cClass &cAgencyATV::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAgencyATVClass = new Fun_Runtime::cClass(0x12065, "cAgencyATV", 0x31F0);
        return *cAgencyATVClass;
    }

    // CD2 0x82FEAC70: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAgencyATVcAgencyCarInheritRegistrar(
        unknown::cAgencyATV::StaticCreateClass(), Vehicle::cAgencyCar::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cAgencyATVRegistrar(
        "cAgencyATV", cAgencyATV::MakeNew, 0x31F0, false);

    // CD2 0x82FEAD28: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAgencyATVSpawningRegistrar(
        cAgencyATV::StaticCreateClass(), cAgencyATV::SpawnFromPrototype);

    RWS::CAttributeHandler *cAgencyATV::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAgencyATVPrototype(packet);
    }

    const char *cAgencyATV::RetClassName() const
    {
        return "cAgencyATV";
    }

    RWS::CAttributeHandler *cAgencyATV::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cAgencyATV;
        return 0;
    }

    const Fun_Runtime::cClass &cAgencyATV::RetClass() const
    {
        return *ms_pcAgencyATVClass;
    }

    bool cAgencyATV::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgencyATVClass->IsA(c);
    }

    cAgencyATV::~cAgencyATV()
    {
        for (unsigned char i = 0; i < 11; ++i)
        {
            if (m_apEffectInstance[i])
            {
                m_apEffectInstance[i]->StopEmitters();
                m_apEffectInstance[i]->SetAsOrphan();
                VFX::g_pParticleEffectManager->TerminateParticleEffect(m_apEffectInstance[i]);
                m_apEffectInstance[i]->Release();
                m_apEffectInstance[i] = 0;
            }
        }
    }

    bool cAgencyATV::IsOkToInteract()
    {
        return IsUpRight() && IsDoorAngleOk() && !IsSeatDoorLocked(0);
    }

    Fun_Runtime::RetVal cAgencyATVPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    Fun_Runtime::RetVal cAgencyATV::Init(GOM::cObjectPrototype *pPrototype)
    {
        cCar::Init(pPrototype);
        SetupTurret();
        m_nResetStateField = 0;
        return Ret_OK;
    }

    Fun_Runtime::RetVal cAgencyATV::Reinitialise(const Fun_Runtime::Mtx &mTransform)
    {
        cCar::Reinitialise(mTransform);
        SetupTurret();
        m_nResetStateField = 0;
        return Ret_OK;
    }

    Fun_Runtime::RetVal cAgencyATV::Slot37()
    {
        cCar::Slot37();
        SetupTurret();
        m_nResetStateField = 0;
        return Ret_OK;
    }

    // CD2 0x826E8CC0.
    void cAgencyATV::SetupTurret()
    {
        Fun_Runtime::Vec3 offset;
        offset.Set(0.0f, Vehicle::cVehicleWeaponProfile::RetRocketGunCarCrosshairHeight(), 0.0f);
        m_Turret.SetCrosshairOffset(offset);
        m_Turret.SetReplicationHost(this);
        m_Turret.SetParent(this);
        m_Turret.SetReplicationBaseField(25);
        if (m_pPrototype)
        {
            const cAgencyATVPrototype *prototype = static_cast<const cAgencyATVPrototype *>(m_pPrototype);
            m_Turret.m_fMinPitch = prototype->m_fTurretMinPitch;
            m_Turret.m_fMaxPitch = prototype->m_fTurretMaxPitch;
            m_Turret.m_fPitchRate = prototype->m_fTurretPitchRate;
            m_Turret.m_fYawRate = prototype->m_fTurretYawRate;
            m_Turret.m_fYawInterpRate = 150.0f;
        }
    }

    void cAgencyATV::ReplicateInitialFields()
    {
        cCar::ReplicateInitialFields();
        g_pActiveReplicationClass->_AllocateUInt8Bits(m_ucReplicatedBits, 0x17, 3, sReplicatedField::Normal);
        g_pActiveReplicationClass->_AllocateUInt8(m_ucReplicatedValue, 0x18, sReplicatedField::Normal);
        m_Turret.ReplicateInitialFields();
    }

    void cAgencyATV::ReplicateFields()
    {
        cCar::ReplicateFields();
        unsigned char nBits = m_ucReplicatedBits;
        ReplicateUInt8(&nBits, 0x17, 3);
        unsigned char nValue = m_ucReplicatedValue;
        ReplicateUInt8(&nValue, 0x18);
        if (m_iReadWrite == 199)
        {
            SetReplicatedBits(nBits);
            m_ucReplicatedValue = nValue;
        }
        m_Turret.ReplicateFields(false);
    }

    // CD2 0x826E8950; the name is ours.
    void cAgencyATV::SetReplicatedBits(unsigned char nBits)
    {
        if (RetVehicleAudio().IsRegistered())
        {
            unsigned char nChanged = (m_ucReplicatedBits ^ nBits) & nBits;
            if (nChanged & 2)
                RetVehicleAudio().OneShot(static_cast<Audio::eOneShotEvent>(0x82));
            else if (nChanged & 1)
                RetVehicleAudio().OneShot(static_cast<Audio::eOneShotEvent>(0x83));
        }
        m_ucReplicatedBits = nBits;
    }

    unsigned int cAgencyATV::GetMaxReplicatedFields() const
    {
        return 27;
    }
}
