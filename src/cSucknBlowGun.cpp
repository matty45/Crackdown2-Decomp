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
#include "PHYSICS/cPhysicsWorld.h"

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

    Fun_Runtime::RetVal cSucknBlowGun::Term()
    {
        cCWWeapon::Term();
        ClearTargets(true);
        if (m_apAttackEffects[3])
        {
            m_apAttackEffects[3]->FadeOut(0.1f, true);
            m_apAttackEffects[3]->SetAsOrphan();
            m_apAttackEffects[3]->Release();
            m_apAttackEffects[3] = 0;
        }
        if (m_apAttackEffects[2])
        {
            m_apAttackEffects[2]->FadeOut(0.1f, true);
            m_apAttackEffects[2]->SetAsOrphan();
            m_apAttackEffects[2]->Release();
            m_apAttackEffects[2] = 0;
        }
        if (m_apAttackEffects[1])
        {
            m_apAttackEffects[1]->FadeOut(0.1f, true);
            m_apAttackEffects[1]->SetAsOrphan();
            m_apAttackEffects[1]->Release();
            m_apAttackEffects[1] = 0;
        }
        if (m_apAttackEffects[0])
        {
            m_apAttackEffects[0]->FadeOut(0.1f, true);
            m_apAttackEffects[0]->SetAsOrphan();
            m_apAttackEffects[0]->Release();
            m_apAttackEffects[0] = 0;
        }
        return Ret_OK;
    }

    void cSucknBlowGun::OnEnterAttackState(int state)
    {
        switch (static_cast<unsigned char>(state))
        {
        case 3:
            if (m_nAttackState == 2)
            {
                if (m_apAttackEffects[0])
                {
                    m_apAttackEffects[0]->FadeOut(0.1f, true);
                    m_apAttackEffects[0]->SetAsOrphan();
                    m_apAttackEffects[0]->Release();
                    m_apAttackEffects[0] = 0;
                }
                if (m_apAttackEffects[3])
                {
                    m_apAttackEffects[3]->FadeOut(0.1f, true);
                    m_apAttackEffects[3]->SetAsOrphan();
                    m_apAttackEffects[3]->Release();
                    m_apAttackEffects[3] = 0;
                }
                if (m_apAttackEffects[1])
                {
                    m_apAttackEffects[1]->FadeOut(0.1f, true);
                    m_apAttackEffects[1]->SetAsOrphan();
                    m_apAttackEffects[1]->Release();
                    m_apAttackEffects[1] = 0;
                }
            }
            else if (m_nAttackState == 1)
            {
                if (m_apAttackEffects[3])
                {
                    m_apAttackEffects[3]->FadeOut(0.1f, true);
                    m_apAttackEffects[3]->SetAsOrphan();
                    m_apAttackEffects[3]->Release();
                    m_apAttackEffects[3] = 0;
                }
            }
            break;
        case 0:
            if (m_apAttackEffects[3])
            {
                m_apAttackEffects[3]->FadeOut(0.1f, true);
                m_apAttackEffects[3]->SetAsOrphan();
                m_apAttackEffects[3]->Release();
                m_apAttackEffects[3] = 0;
            }
            if (m_apAttackEffects[2])
            {
                m_apAttackEffects[2]->FadeOut(0.1f, true);
                m_apAttackEffects[2]->SetAsOrphan();
                m_apAttackEffects[2]->Release();
                m_apAttackEffects[2] = 0;
            }
            if (m_apAttackEffects[1])
            {
                m_apAttackEffects[1]->FadeOut(0.1f, true);
                m_apAttackEffects[1]->SetAsOrphan();
                m_apAttackEffects[1]->Release();
                m_apAttackEffects[1] = 0;
            }
            if (m_apAttackEffects[0])
            {
                m_apAttackEffects[0]->FadeOut(0.1f, true);
                m_apAttackEffects[0]->SetAsOrphan();
                m_apAttackEffects[0]->Release();
                m_apAttackEffects[0] = 0;
            }
            SetTarget(0, 0);
            break;
        }
        m_nAttackState = state;
    }

    // CD2 0x82638288: teardown for the state being left. Bodies are in CD2's order (3, 2, 1).
    void cSucknBlowGun::OnExitAttackState(unsigned char state)
    {
        switch (state)
        {
        case 3:
            if (m_apAttackEffects[2])
            {
                m_apAttackEffects[2]->FadeOut(static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fUnknown470, true);
                m_apAttackEffects[2]->SetAsOrphan();
                m_apAttackEffects[2]->Release();
                m_apAttackEffects[2] = 0;
            }
            SetTarget(0, 0);
            break;
        case 2:
            if (m_apAttackEffects[1])
            {
                m_apAttackEffects[1]->FadeOut(0.1f, true);
                m_apAttackEffects[1]->SetAsOrphan();
                m_apAttackEffects[1]->Release();
                m_apAttackEffects[1] = 0;
            }
            ClearTargets(true);
            break;
        case 1:
            if (m_pPhantom && PHYSICS::cPhysicsUniverse::m_pPrimaryWorld)
            {
                PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removePhantom(m_pPhantom);
                m_pPhantom->removeReference();
                m_pPhantom = 0;
            }
            m_TargetBodies.clear();
            ClearTargets(true);
            break;
        }
    }

    // CD2 0x82638230: leave the old state, then enter and update the new one.
    void cSucknBlowGun::EnterAttackState(int state)
    {
        OnExitAttackState(m_nAttackState);
        OnEnterAttackState(state);
        OnUpdateAttackState(state);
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

    // WIP: 96.7% (87/90 words); only the last three words of the inlined cSafeDeletablePointer temporary
    // destructor (m_pNext/m_pPrev reload order) differ in both builds. Recorded in config/matched_functions.json.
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

    // CD2 0x82638D80: routes the tracked body's position to the pulse effect by mode. Name ours.
    bool cSucknBlowGun::UpdateTargetState(PHYSICS::cBody *pBody, VFX::cParticleEffectInstance **pEffect)
    {
        if (pBody)
        {
            if (m_nTargetUpdateMode == 0)
                return UpdateTargetEffect(pBody->RetPosition(), pEffect);
            if (m_nTargetUpdateMode == 1)
            {
                Fun_Runtime::Vec3 position = RetPulseTargetPosition(pBody);
                Fun_Runtime::Vec3 target(position.x, position.y, position.z);
                UpdatePulseTargetPosition(target);
                return UpdateTargetEffect(position, pEffect);
            }
            return false;
        }
        if (*pEffect)
        {
            (*pEffect)->StopEmitters();
            (*pEffect)->SetAsOrphan();
            (*pEffect)->Release();
            *pEffect = 0;
        }
        return false;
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

    // CD2 0x82639528: clears every target slot; with the flag, also releases each slot's effect and the first
    // attack effect.
    void cSucknBlowGun::ClearTargets(bool bReleaseEffects)
    {
        for (unsigned short i = 0; i < 32; ++i)
        {
            m_aTargets[i].m_Target = 0;
            if (bReleaseEffects && m_aTargets[i].m_pEffect)
            {
                m_aTargets[i].m_pEffect->StopEmitters();
                m_aTargets[i].m_pEffect->SetAsOrphan();
                m_aTargets[i].m_pEffect->Release();
                m_aTargets[i].m_pEffect = 0;
            }
            m_aTargets[i].m_pEffect = 0;
        }
        if (bReleaseEffects && m_apAttackEffects[0])
        {
            m_apAttackEffects[0]->StopEmitters();
            m_apAttackEffects[0]->SetAsOrphan();
            m_apAttackEffects[0]->Release();
            m_apAttackEffects[0] = 0;
        }
        m_apAttackEffects[0] = 0;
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
