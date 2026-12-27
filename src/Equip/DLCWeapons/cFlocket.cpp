// Equip/cFlocket.cpp: cFlocket of Crackdown 2.
// Measurement batch 2 (2026-10-23, Sonnet 5.5): 28 functions byte-exact, 0 tracked as work in progress
// (config/matched_functions.json). Unknown bases and callees are stand-ins named in the header; out-of-line
// callees without a known name are declared as Ext_<address>.
// Equip/cFlocket.cpp: the Flocket (homing swarm) projectile and its attribute prototype, Crackdown 2.
// Measurement batch 2 (gameplay logic). See cFlocket.h for the layout and the stand-in bases.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include <new>
#include "Equip/cFlocket.h"
#include "rw/rwmem.h"
#include "VFX/cGlobalLightPool.h"

namespace VFX
{
    void RemoveGlobalLight(cGlobalLight *);                 // sub_827FC650
    void ReturnLight(cGlobalLightPool *, cGlobalLight *);   // sub_825FF700
}

namespace Equip { class cRegClassC; }

namespace Equip
{
    // Resolves a light name to its table index (sub_827FBF30 in CD2); name is ours.
    char LookupLightID(const char *name);

    const char *const cFlocket::pcFlocketClassID = "cFlocket";

    const Fun_Runtime::cClass &cFlocket::RetClass() const
    {
        return *ms_pcFlocketClass;
    }

    bool cFlocket::IsA(const Fun_Runtime::cClass &test) const
    {
        return ms_pcFlocketClass->IsA(test);
    }

    const char *cFlocket::RetClassName() const
    {
        return pcFlocketClassID;
    }

    RWS::CAttributeHandler *cFlocketPrototype::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cFlocketPrototype(packet);
    }

    RWS::CAttributeHandler *cFlocket::SpawnFromPrototype(GOM::cObjectPrototype *, void *pMem)
    {
        if (pMem)
            return new (pMem) cFlocket();
        return 0;
    }

    Fun_Runtime::cClass &cFlocket::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cFlocket_Class = new Fun_Runtime::cClass(0x605E, "cFlocket", 0x9B0);
        return *cFlocket_Class;
    }

    cFlocket::cFlocket() : m_fFlightTime(0.0f)
    {
        m_pFlockLight = 0;
        m_fVertAcc = 0.0f;
        m_fHorizAcc = 0.0f;
    }

    cFlocket::~cFlocket()
    {
    }

    cFlocketPrototype::cFlocketPrototype(const RWS::CAttributePacket &packet)
        : cHWProjectilePrototype(packet)
    {
        m_nLightID = -1;
        m_fLightScaleSml = 0.5f;
        m_fLightScaleLge = 3.0f;
        m_fLightZOffset = -0.4f;
        m_fLaunchOffset = 0.05f;
        m_fVertAccMin = 20.0f;
        m_fVertAccMax = 50.0f;
        m_fHorizAccMin = -50.0f;
        m_fHorizAccMax = 50.0f;
        m_fFlockTime = 0.3f;
        m_fOscilFalloffTimeRecip = 1.0f / 6.0f;
        m_fToTargetAcc = 100.0f;
        m_fVertDec = 1.0f;
        m_fAirDec = 3.0f;
        m_fHorizOscil = 0.25f;
    }

    void cFlocketPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cHWProjectilePrototype::HandleAttributes(packet);
        for (RWS::CAttributeCommandIterator it(packet, cFlocket::pcFlocketClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
                m_nLightID = LookupLightID(it->GetAs_char_ptr());
                break;
            case 1:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fLightScaleSml = mem; }
                break;
            case 2:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fLightScaleLge = mem; }
                break;
            }
        }
    }

    inline void cFlocket::DestroyFlocketLight()
    {
        if (m_pFlockLight)
        {
            VFX::RemoveGlobalLight((VFX::cGlobalLight *)m_pFlockLight);
            VFX::ReturnLight(&VFX::g_GlobalLightPool, (VFX::cGlobalLight *)m_pFlockLight);
            m_pFlockLight = 0;
        }
    }

    void cFlocket::UpdateAttachedEffect()
    {
        cHWProjectile::UpdateAttachedEffect();
        if (m_pFlockLight)
            UpdateFlocketLight();
    }

    void cFlocket::ReleaseEffect()
    {
        cHWProjectile::ReleaseEffect();
        DestroyFlocketLight();
    }

    void cFlocket::ReplicateInitialFields()
    {
        cHWProjectile::ReplicateInitialFields();
        __vector4 vMovementHint;
        m_vMovementHint.GetReplicatedVector(vMovementHint);
        g_pActiveReplicationClass->_Allocate16BitVector3(vMovementHint, 24, (sReplicatedField::etReplicatedFieldState)(
            sReplicatedField::WriteReliable | sReplicatedField::WriteFastOnChange));
        g_pActiveReplicationClass->_AllocateFloat(m_fVertAcc, 25, sReplicatedField::Normal);
        g_pActiveReplicationClass->_AllocateFloat(m_fHorizAcc, 26, sReplicatedField::Normal);
    }

    void cFlocket::ReplicateFields()
    {
        cHWProjectile::ReplicateFields();
        Fun_Runtime::Vec3 *pHint = &m_vMovementHint;
        __vector4 v;
        pHint->GetReplicatedVector(v);
        Replicate16BitVector3(&v, 24);
        ReplicateFloat(&m_fVertAcc, 25);
        ReplicateFloat(&m_fHorizAcc, 26);
        if (m_iReadWrite == 199)
        {
            pHint->x = v.x;
            pHint->y = v.y;
            pHint->z = v.z;
        }
    }
    static RWS::CClassFactory::CRegistrar cFlocketRegistrar(
        "cFlocket", cFlocketPrototype::MakeNew, 0x9B0, false);

    Fun_Runtime::RetVal cFlocketPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    const Fun_Runtime::cClass *cFlocket::ms_pcFlocketClass = &cFlocket::StaticCreateClass();

    // CD2 0x82FD19F8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cFlocketcHWProjectileInheritRegistrar(
        Equip::cFlocket::StaticCreateClass(), Equip::cHWProjectile::StaticCreateClass());

    // CD2 0x82FD1AB0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cFlocketSpawningRegistrar(
        cFlocket::StaticCreateClass(), cFlocket::SpawnFromPrototype);
}
