// src/cSucknBlowGun.cpp
//
// Class: cSucknBlowGun (namespace: unknown). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cSucknBlowGun.cpp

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
#include "Equip/cCWWeapon.h"
#include "rws/classfactory.h"
#include "unknown/cSucknBlowGun.h"
#include "cd2/memory.h"
#include "fun_runtime/mtx.h"
#include "unknown/cSucknBlowGunPrototype.h"
#include "PHYSICS/cStaticBody.h"
#include "CHARACTER/cCwGoliathCharacterWrapper.h"
#include "Prop/cProp.h"

namespace unknown
{
    const Fun_Runtime::cClass *cSucknBlowGun::ms_pcSucknBlowGunClass = &cSucknBlowGun::StaticCreateClass();

    const Fun_Runtime::cClass &cSucknBlowGun::RetClass() const
    {
        return *ms_pcSucknBlowGunClass;
    }

    bool cSucknBlowGun::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcSucknBlowGunClass->IsA(c);
    }

    float cSucknBlowGun::RetAttackDuration() const
    {
        return m_fAttackTimer;
    }

    Fun_Runtime::cClass &cSucknBlowGun::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cSucknBlowGunClass = new Fun_Runtime::cClass(0x27418, "cSucknBlowGun", 0xDF0);
        return *cSucknBlowGunClass;
    }

    Fun_Runtime::RetVal cSucknBlowGun::Init(const GOM::cSpawner *spawner)
    {
        Fun_Runtime::RetVal result = cCWWeapon::Init(spawner);
        if (result != 0)
        {
            m_bInfiniteAmmo = true;
            SetInfiniteClip(true);
        }
        return result;
    }

    bool cSucknBlowGun::BeginAttack()
    {
        if (m_nAttackState == 0
            && m_fAttackRange >= static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fAttackRange)
            EnterAttackState(1);
        return false;
    }

    static RWS::CClassFactory::CRegistrar cSucknBlowGunRegistrar(
        "cSucknBlowGun", cSucknBlowGun::MakeNew, 0xDF0, false);

    // CD2 0x82FD3F00: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cSucknBlowGuncCWWeaponInheritRegistrar(
        unknown::cSucknBlowGun::StaticCreateClass(), Equip::cCWWeapon::StaticCreateClass());

    // CD2 0x82FD3FB8: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cSucknBlowGunSpawningRegistrar(
        cSucknBlowGun::StaticCreateClass(), cSucknBlowGun::SpawnFromPrototype);

    RWS::CAttributeHandler *cSucknBlowGun::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cSucknBlowGunPrototype(packet);
    }

    bool cSucknBlowGun::InitiateReload()
    {
        return cWeapon::InitiateReload();
    }

    // CD2 0x82638860: per-state target update, then the pulse subobject's Update. Name ours.
    // State 0 exits through its own Update call; CD2's optimizer merges it with the shared one after the switch,
    // which is why the switch is a four-case table (case 0 -> the merged tail) rather than a compare chain.
    void cSucknBlowGun::UpdateAttackStateEffects()
    {
        switch (m_nAttackState)
        {
        case 0:
            m_Pulse.Update();
            return;
        case 1:
            for (unsigned short i = 0; i < 32; ++i)
                UpdateTargetState(m_aTargets[i].m_Target, &m_aTargets[i].m_pEffect);
            break;
        case 2:
            UpdateTargetState(m_pTarget, m_apAttackEffects);
            UpdatePulseAim();
            break;
        case 3:
            UpdatePulseTarget();
            break;
        }
        m_Pulse.Update();
    }

    unsigned int cSucknBlowGun::RetTargetObjectID()
    {
        PHYSICS::cNetDynamicBody *pBody = m_pTarget;
        if (pBody != 0 && pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass))
            return pBody->m_nObjectID;
        return 0;
    }

    // WIP: 99.9% instruction match; only the last three words of the inlined cSafeDeletablePointer
    // temporary destructor differ in register numbering. Kept in source; no manifest entry was added.
    int cSucknBlowGun::FindOrAddTarget(PHYSICS::cBody *pBody)
    {
        int index = -1;
        if (pBody != 0)
        {
            for (unsigned short i = 0; i < 32; ++i)
            {
                if (m_aTargets[i].m_Target == pBody)
                {
                    index = i;
                    break;
                }
            }
            if (index == -1)
            {
                unsigned short i = 0;
                for (;;)
                {
                    if (i >= 32)
                        return -1;
                    if (m_aTargets[i].m_Target == 0)
                    {
                        index = i;
                        break;
                    }
                    ++i;
                }
            }
            if (index < 0)
                return index;
            m_aTargets[index].m_Target = pBody;
        }
        return index;
    }

    // CD2 0x826369B0: accepts static bodies, goliaths and fixed props, else compares the body's mass with the
    // prototype threshold. Name ours.
    bool cSucknBlowGun::IsValidTarget(PHYSICS::cNetDynamicBody *pBody)
    {
        if (pBody == 0
            || pBody->IsA(*PHYSICS::cStaticBody::ms_pcStaticBodyClass)
            || pBody->IsA(*CHARACTER::cCwGoliathCharacterWrapper::ms_pcCwGoliathCharacterWrapperClass)
            || (pBody->IsA(*Prop::cProp::ms_pcPropClass)
                && (static_cast<Prop::cProp *>(pBody)->RetMotionType() == Prop::eMT_FIXEDUNTILBROKEN
                    || static_cast<Prop::cProp *>(pBody)->RetMotionType() == Prop::eMT_FIXED)))
            return true;
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        if (pBody->vf107() > pPrototype->m_fTargetMassThreshold)
            return true;
        return false;
    }

    unsigned char cSucknBlowGun::RetReplicatedStateMask()
    {
        unsigned char mask = 0;
        if (m_nAttackState < 4)
            mask = 1 << m_nAttackState;
        PHYSICS::cNetDynamicBody *pBody = m_pTarget;
        if (pBody != 0 && pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass))
        {
            int shift = 0;
            switch (pBody->GetReplicatedObjectType())
            {
            case 4:
                shift = 2;
                break;
            case 3:
                shift = 0;
                break;
            case 2:
                shift = 1;
                break;
            }
            mask |= 1 << (unsigned char)(shift + 4);
        }
        return mask;
    }

    Fun_Runtime::OldVec3 cSucknBlowGun::RetWorldPosition()
    {
        Fun_Runtime::Mtx matrix;
        vf406(&matrix);
        return matrix.m_Pos;
    }

    void cSucknBlowGun::vf406(Fun_Runtime::Mtx *pMtx)
    {
        cCWWeapon::vf406(pMtx);
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        pMtx->TranslatePre(pPrototype->m_vRawOffset);
    }

    // CD2 0x82639400: bounds-check the index, clear the slot's body pointer and release its effect.
    void cSucknBlowGun::RemoveTarget(int index)
    {
        if (index < 0 || index >= 32)
            return;
        m_aTargets[index].m_Target = 0;
        if (m_aTargets[index].m_pEffect)
        {
            m_aTargets[index].m_pEffect->StopEmitters();
            m_aTargets[index].m_pEffect->SetAsOrphan();
            m_aTargets[index].m_pEffect->Release();
            m_aTargets[index].m_pEffect = 0;
        }
    }

    const char *cSucknBlowGun::RetClassName() const
    {
        return "cSucknBlowGun";
    }

    RWS::CAttributeHandler *cSucknBlowGun::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cSucknBlowGun;
        return 0;
    }

    Fun_Runtime::RetVal cSucknBlowGunPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
