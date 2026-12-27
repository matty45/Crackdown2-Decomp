// src/cSucknBlowGun.cpp
//
// Class: cSucknBlowGun (namespace: unknown). Set up automatically. The address range and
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
#include "Audio/cWeaponGameObject.h"
#include "network/netcrackdown.h"
#include "network/SNetworkHeader.h"
#include "PLAYER/cPlayer.h"
#include "Vehicle/cVehicle.h"
#include "Input/cControlInput.h"
#include "Input/cGameControlManager.h"
#include "Input/InputInitialisation.h"
#include "TGT/cPlayerTargeting.h"
#include "Havok/hkAabb.h"
#include "Havok/hkAabbPhantom.h"
#include "PHYSICS/cRaycast.h"
#include "PHYSICS/PhysicsConversions.h"
#include "VFX/cParticleEffectManager.h"
#include "VFX/cVFXPriorityTable.h"
#include "fun_runtime/maths.h"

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

    cSucknBlowGun::cSucknBlowGun()
    {
        m_nAttackState = 0;
        m_nPreviousAttackState = 0;
        m_pTarget = 0;
        m_fRechargeTime = 0.0f;
        m_fCooldownTime = 0.0f;
        m_pPhantom = 0;
        m_nTargetUpdateMode = 1;
        m_apAttackEffects[1] = 0;
        m_apAttackEffects[2] = 0;
        m_apAttackEffects[3] = 0;
        ClearTargets(false);
    }

    void cSucknBlowGun::ReplicateAttackState(unsigned char nStateMask, unsigned int nTargetID)
    {
        int nState = 0;
        switch (nStateMask & 0xF)
        {
        case 1:
            nState = 0;
            break;
        case 2:
            nState = 1;
            break;
        case 4:
            nState = 2;
            break;
        case 8:
            nState = 3;
            break;
        }
        int nObjectType = SNetworkHeader::eNDT_Invalid;
        PHYSICS::cBody *pBody = 0;
        switch (nStateMask >> 4)
        {
        case 1:
            nObjectType = SNetworkHeader::eNDT_Vehicle;
            break;
        case 2:
            nObjectType = SNetworkHeader::eNDT_NPC;
            break;
        case 4:
            nObjectType = SNetworkHeader::eNDT_Prop;
            break;
        }
        if (nTargetID != 0)
        {
            pBody = static_cast<PHYSICS::cBody *>(Network::FindReplicatedObjectType(nTargetID, nObjectType));
            if (!pBody || !pBody->IsA(*PHYSICS::cBody::ms_pcBodyClass))
            {
                pBody = 0;
                if (nState == 2)
                    nState = 1;
            }
        }
        SetTarget(pBody, RetOwnerCharacter());
        unsigned char nNewState = nState;
        OnExitAttackState(m_nAttackState);
        OnEnterAttackState(nNewState);
        OnUpdateAttackState(nNewState);
    }

    Fun_Runtime::RetVal cSucknBlowGun::Init(GOM::cObjectPrototype *pPrototype)
    {
        Fun_Runtime::RetVal result = cCWWeapon::Init(pPrototype);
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

    void cSucknBlowGun::TickUpdate(float fDeltaTime)
    {
        cCWWeapon::TickUpdate(fDeltaTime);
        if (!IsInfiniteClip())
            SetInfiniteClip(true);
        if (!m_bInfiniteAmmo)
            m_bInfiniteAmmo = true;

        const CHARACTER::cCharacter *pOwner = RetOwnerCharacter();
        if (m_nAttackState != 0
            && (!CanAttack() || !pOwner || pOwner->IsUsingRagdoll() || (pOwner->RetActionManager().m_nFlags5E7 & 0x80)))
        {
            EnterAttackState(0);
            Audio::cWeaponGameObject::StopFiring(&m_WeaponPhysicsAudio);
        }

        switch (m_nAttackState)
        {
        case 0:
            m_fRechargeTime += fDeltaTime;
            if (m_fRechargeTime > static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetRechargeDuration())
                m_fRechargeTime = static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetRechargeDuration();
            break;
        case 1:
            UpdatePulling(fDeltaTime);
            break;
        case 2:
            UpdateHolding(fDeltaTime);
            break;
        case 3:
        {
            Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
            if (pController)
            {
                if (pController->RetActionInput(GA_DRIVING_ACCELERATE).HasInput())
                    break;
                m_fCooldownTime += fDeltaTime;
                if (m_fCooldownTime > static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetCooldownDuration())
                    m_fCooldownTime = static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetCooldownDuration();
                if (m_fCooldownTime != static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetCooldownDuration())
                    break;
            }
            EnterAttackState(0);
            break;
        }
        }
        UpdateAttackStateEffects();

        if (RetOwnerCharacter() && RetOwnerCharacter()->RetScriptPosition().y > 900.0f)
            EnterAttackState(3);

        // const: CD2 masks both flags only at the comparison; without it the compiler masks the first as it is set.
        const bool bWasFiring = m_nPreviousAttackState == 1 || m_nPreviousAttackState == 2;
        const bool bIsFiring = m_nAttackState == 1 || m_nAttackState == 2;
        if (bWasFiring != bIsFiring)
        {
            if (bIsFiring)
            {
                Audio::cWeaponGameObject::Init("WEPTUR11_TAGLAUNCHER", &m_WeaponPhysicsAudio);
                const CHARACTER::cCharacter *pOwner = RetOwnerCharacter();
                unsigned char nFirearmsLevel = pOwner ? pOwner->RetFirearmsLevel() : 1;
                Audio::cWeaponGameObject::StartFiring(true, nFirearmsLevel,
                    false, true, &m_WeaponPhysicsAudio);
            }
            else
                Audio::cWeaponGameObject::StopFiring(&m_WeaponPhysicsAudio);
        }
        m_nPreviousAttackState = m_nAttackState;
    }

    void cSucknBlowGun::SetTarget(PHYSICS::cBody *pBody, const CHARACTER::cCharacter *pOwner)
    {
        if (m_pTarget)
        {
            PHYSICS::cBody *pOldBody = m_pTarget;
            if (pOldBody && pOldBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass) && pOldBody->IsAuthority())
            {
                static_cast<PHYSICS::cNetDynamicBody *>(pOldBody)->SetOwnerShipLocked(false);
                static_cast<PHYSICS::cNetDynamicBody *>(pOldBody)->SetHeldBySucknBlowGun(false);
            }
            m_pTarget = 0;
        }
        if (pBody)
        {
            if (pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass))
            {
                if (pBody->IsA(*Vehicle::cVehicle::ms_pcVehicleClass))
                {
                    Vehicle::cVehicle *pVehicle = static_cast<Vehicle::cVehicle *>(pBody);
                    if (pVehicle->HasSatchelCharges())
                        pVehicle->DetachAllSatchelCharges();
                }
                else if (pBody->IsA(*Prop::cProp::ms_pcPropClass))
                {
                    Prop::cProp *pProp = static_cast<Prop::cProp *>(pBody);
                    if (pProp->HasSatchelCharges())
                        pProp->DetachAllSatchelCharges();
                }
                else if (pBody->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
                {
                    CHARACTER::cCharacter *pCharacter = static_cast<CHARACTER::cCharacter *>(pBody);
                    if (pCharacter->HasSatchelCharges())
                        pCharacter->DetachAllSatchelCharges();
                }
                if (pOwner->IsAuthority())
                    static_cast<PHYSICS::cNetDynamicBody *>(pBody)->SetOwnerShipLocked(true);
                static_cast<PHYSICS::cNetDynamicBody *>(pBody)->SetHeldBySucknBlowGun(true);
            }
            m_pTarget = pBody;
        }
    }

    void cSucknBlowGun::GetAimDirection(Fun_Runtime::Vec3 &vDirection, CHARACTER::cCharacter *pCharacter, PHYSICS::cBody *pIgnore)
    {
        Fun_Runtime::Vec3 vPosition = pCharacter->RetScriptPosition();
        Fun_Runtime::Vec3 vTarget = vPosition + pCharacter->RetTransform().GetAt();
        PLAYER::cPlayer *pPlayer = pCharacter->RetPlayer();
        if (pPlayer)
        {
            cGameBase *pHitTarget = 0;
            static_cast<TGT::cPlayerTargeting *>(pPlayer->RetCharacter()->RetTargeting())->DoTargetingTrace(&vTarget, &pHitTarget, pIgnore);
        }
        vDirection = vTarget - vPosition;
        vDirection.Normalize();
    }

    void cSucknBlowGun::LaunchTarget()
    {
        PHYSICS::cBody *pBody = m_pTarget;
        CHARACTER::cCharacter *pOwner = const_cast<CHARACTER::cCharacter *>(RetOwnerCharacter());
        Fun_Runtime::Vec3 vDirection;
        GetAimDirection(vDirection, pOwner, pBody);
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        Fun_Runtime::Vec3 vImpulse = vDirection * (pBody->RetMass() * pPrototype->m_fLaunchSpeed);
        pBody->SetActivator(pOwner->m_pController);
        pBody->SetActivationType(1);
        StartPulse(pOwner, Fun_Runtime::Vec3(vDirection.x, vDirection.y, vDirection.z));
        pBody->ApplyLinearImpulse(vImpulse);
        pBody->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass);
        SetTarget(0, 0);
    }

    void cSucknBlowGun::ReleaseUntrackedBody(PHYSICS::cBody *pBody)
    {
        if (pBody && pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass) && pBody->IsAuthority())
        {
            PHYSICS::cNetDynamicBody *pNetBody = static_cast<PHYSICS::cNetDynamicBody *>(pBody);
            if (pNetBody->IsHeldBySucknBlowGun())
            {
                bool bTracked = false;
                if (PLAYER::cPlayer::RetLocalPlayer()
                    && PLAYER::cPlayer::RetLocalPlayerCharacter()->RetCurrentPrimaryEquipment()
                    && PLAYER::cPlayer::RetLocalPlayerCharacter()->RetCurrentPrimaryEquipment()->IsA(*ms_pcSucknBlowGunClass))
                {
                    cSucknBlowGun *pGun =
                        static_cast<cSucknBlowGun *>(PLAYER::cPlayer::RetLocalPlayerCharacter()->RetCurrentPrimaryEquipment());
                    unsigned int nObjectID = pNetBody->m_nObjectID;
                    bTracked = pGun->RetTargetObjectID() == nObjectID;
                }
                if (!bTracked)
                    pNetBody->SetHeldBySucknBlowGun(false);
            }
        }
    }

    void cSucknBlowGun::OnEnterAttackState(unsigned char state)
    {
        switch (state)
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

    void cSucknBlowGun::OnUpdateAttackState(unsigned char state)
    {
        m_fRechargeTime = 0.0f;
        switch (state)
        {
        case 1:
        {
            const CHARACTER::cCharacter *pOwner = RetOwnerCharacter();
            if (pOwner && m_nTargetUpdateMode == 0)
            {
                Fun_Runtime::Vec3 vPosition = pOwner->RetScriptPosition();
                Fun_Runtime::Vec3 vAt = pOwner->RetTransform().GetAt();
                float fHalfRange = static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fRange * 0.5f;
                Fun_Runtime::Vec3 vHalfExtents(fHalfRange);
                Fun_Runtime::Vec3 vCentre = vPosition + vAt * fHalfRange;
                Fun_Runtime::Vec3 vMin = vCentre - vHalfExtents;
                Fun_Runtime::Vec3 vMax = vCentre + vHalfExtents;
                hkAabb aabb;
                Vec3TohkVector4(vMin, aabb.m_min);
                Vec3TohkVector4(vMax, aabb.m_max);
                m_pPhantom = new hkAabbPhantom(aabb, 0x19);
                PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->addPhantom(m_pPhantom);
            }
            break;
        }
        case 3:
            SetTarget(0, 0);
            break;
        }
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
    void cSucknBlowGun::EnterAttackState(unsigned char state)
    {
        OnExitAttackState(m_nAttackState);
        OnEnterAttackState(state);
        OnUpdateAttackState(state);
    }

    bool cSucknBlowGun::BeginAttack()
    {
        if (m_nAttackState == 0
            && m_fRechargeTime >= static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetRechargeDuration())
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
        PHYSICS::cBody *pBody = m_pTarget;
        if (pBody != 0 && pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass))
            return static_cast<PHYSICS::cNetDynamicBody *>(pBody)->m_nObjectID;
        return 0;
    }

    // The slot that holds a body, or with 0 a free one. Name ours: CD2 expands it twice in FindOrAddTarget (0x82639298),
    // whose last two loads are in this order only when the searches are a function of their own.
    inline int cSucknBlowGun::FindTarget(PHYSICS::cBody *pBody)
    {
        for (unsigned short i = 0; i < 32; ++i)
        {
            if (m_aTargets[i].m_Target == pBody)
                return i;
        }
        return -1;
    }

    int cSucknBlowGun::FindOrAddTarget(PHYSICS::cBody *pBody)
    {
        int index = -1;
        if (pBody != 0)
        {
            index = FindTarget(pBody);
            if (index == -1)
                index = FindTarget(0);
            if (index >= 0)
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
        if (pBody->RetMass() > pPrototype->m_fTargetMassThreshold)
            return true;
        return false;
    }

    void cSucknBlowGun::GetHoldPosition(Fun_Runtime::Vec3 &vPosition, float &fRadius, PHYSICS::cBody *pBody)
    {
        const CHARACTER::cCharacter *pOwner = RetOwnerCharacter();
        hkAabb aabb;
        pBody->GetLocalAABB(&aabb);
        Fun_Runtime::Vec3 vMin;
        Fun_Runtime::Vec3 vMax;
        // Each corner is copied whole first: only then are the two default-constructed corners written as vectors (see
        // hkVector4's constructor), as CD2 does.
        hkVector4 vCornerMin = aabb.m_min;
        hkVector4 vCornerMax = aabb.m_max;
        hkVector4ToVec3(vCornerMin, vMin);
        hkVector4ToVec3(vCornerMax, vMax);
        fRadius = Length(vMin - vMax) * 0.5f;
        Fun_Runtime::Vec3 vDirection;
        GetAimDirection(vDirection, const_cast<CHARACTER::cCharacter *>(pOwner), pBody);
        Fun_Runtime::Vec3 vOffset;
        vOffset.y = static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fHoldHeight;
        Fun_Runtime::Vec3 vHold =
            vDirection * (static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fHoldHeight * (4.0f / 3.0f) + fRadius);
        vHold += vOffset;
        vPosition = pOwner->RetScriptPosition() + vHold;
    }

    unsigned char cSucknBlowGun::RetReplicatedStateMask()
    {
        unsigned char mask = 0;
        if (m_nAttackState < 4)
            mask = 1 << m_nAttackState;
        PHYSICS::cBody *pBody = m_pTarget;
        if (pBody != 0 && pBody->IsA(*PHYSICS::cNetDynamicBody::ms_pcNetDynamicBodyClass))
        {
            int shift = 0;
            switch (static_cast<PHYSICS::cNetDynamicBody *>(pBody)->GetReplicatedObjectType())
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

    Fun_Runtime::Vec3 cSucknBlowGun::RetWorldPosition()
    {
        Fun_Runtime::Mtx matrix;
        vf406(&matrix);
        return matrix.GetPos();
    }

    bool cSucknBlowGun::UpdateTargetEffect(const Fun_Runtime::Vec3 &position, VFX::cParticleEffectInstance **pEffect)
    {
        RetOwnerCharacter();
        Fun_Runtime::Vec3 vStart = RetWorldPosition();
        Fun_Runtime::Vec3 vDirection = Fun_Runtime::Vec3(position.x, position.y, position.z) - vStart;
        float fDistanceSq = LengthSq(vDirection);
        if (fDistanceSq > EPSILON)
        {
            cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
            if (pPrototype->m_bCentreTargetEffect)
                vStart += vDirection * 0.5f;
            Fun_Runtime::Mtx matrix = Fun_Runtime::CreateOrthonormal(vStart, vDirection);
            float fWidth = static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_fTargetEffectWidth;
            matrix.ScalePre(Fun_Runtime::Vec3(fWidth, fWidth, sqrtf(fDistanceSq)));
            if (!*pEffect)
            {
                if (m_nAttackState == 2)
                    VFX::cParticleEffectManager::SpawnParticleEffect(static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_nTargetEffectID,
                        &matrix, 0, pEffect, VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_GrenadeTrail));
            }
            else
                (*pEffect)->SetMatrix(&matrix);
            return true;
        }
        return false;
    }

    Fun_Runtime::Vec3 cSucknBlowGun::RetPulseTargetPosition(PHYSICS::cBody *pBody)
    {
        if (pBody->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
        {
            Fun_Runtime::Vec3 vCentre;
            pBody->GetCenterPosition(&vCentre);
            return Fun_Runtime::Vec3(vCentre.x, vCentre.y, vCentre.z);
        }
        PHYSICS::tRayCastResult result;
        Fun_Runtime::Vec3 vStart = RetWorldPosition();
        Fun_Runtime::Vec3 vEnd = RetTargetPosition();
        Fun_Runtime::Vec3 vPosition(vEnd.x, vEnd.y, vEnd.z);
        Fun_Runtime::Vec3 vDirection = vEnd - vStart;
        vEnd += vDirection;
        if (PHYSICS::cRayCast::CastRayObject(vStart, vEnd, &result, pBody->RetPtrCollidable(), pBody))
            vPosition = vStart + vDirection * result.fMinDist;
        return Fun_Runtime::Vec3(vPosition.x, vPosition.y, vPosition.z);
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

    void cSucknBlowGun::UpdatePulseTarget()
    {
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        Fun_Runtime::Mtx matrix;
        vf406(&matrix);
        matrix.ScalePre(pPrototype->m_vMuzzlePulseScale);
        if (!m_apAttackEffects[2])
            VFX::cParticleEffectManager::SpawnParticleEffect(static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_nPulseEffectID,
                &matrix, 0, &m_apAttackEffects[2], VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_GrenadeTrail));
        else
            m_apAttackEffects[2]->SetMatrix(&matrix);
    }

    void cSucknBlowGun::vf406(Fun_Runtime::Mtx *pMtx)
    {
        cCWWeapon::vf406(pMtx);
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        pMtx->TranslatePre(pPrototype->m_vRawOffset);
    }

    void cSucknBlowGun::UpdatePulseAim()
    {
        if (m_pTarget)
        {
            cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
            Fun_Runtime::Mtx matrix;
            vf406(&matrix);
            matrix.ScalePre(pPrototype->m_vHoldEffectScale);
            if (!m_apAttackEffects[3])
                VFX::cParticleEffectManager::SpawnParticleEffect(static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_nHoldEffectID,
                    &matrix, 0, &m_apAttackEffects[3], VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_GrenadeTrail));
            else
                m_apAttackEffects[3]->SetMatrix(&matrix);
        }
        UpdatePulseTarget();
    }

    void cSucknBlowGun::UpdatePulseTargetPosition(const Fun_Runtime::Vec3 &position)
    {
        cSucknBlowGunPrototype *pPrototype = static_cast<cSucknBlowGunPrototype *>(m_pPrototype);
        Fun_Runtime::Mtx matrix;
        matrix.SetPos(position);
        matrix.ScalePre(pPrototype->m_vTargetPulseScale);
        if (!m_apAttackEffects[1])
            VFX::cParticleEffectManager::SpawnParticleEffect(pPrototype->m_nPulseEffectID, &matrix, 0, &m_apAttackEffects[1],
                VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_GrenadeTrail));
        else
            m_apAttackEffects[1]->SetMatrix(&matrix);
    }

    Fun_Runtime::Vec3 cSucknBlowGun::RetTargetPosition()
    {
        if (m_pTarget)
        {
            PHYSICS::cBody *pBody = m_pTarget;
            return m_vTargetOffset + pBody->RetPosition();
        }
        return Fun_Runtime::Vec3(m_vTargetOffset.x, m_vTargetOffset.y, m_vTargetOffset.z);
    }

    void cSucknBlowGun::StartPulse(CHARACTER::cCharacter *pOwner, const Fun_Runtime::Vec3 &vDirection)
    {
        Fun_Runtime::Mtx matrix;
        vf406(&matrix);
        bool bRender = pOwner->RetDistToPlayerSq() < 160000.0f;
        m_Pulse.Start(matrix.m_Pos, Fun_Runtime::Vec3(vDirection.x, vDirection.y, vDirection.z),
            &static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->m_PulseProfile, pOwner, pOwner->IsAuthority(), bRender, m_pTarget);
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

    PHYSICS::cBody *cSucknBlowGun::PickTarget(Fun_Runtime::Vec3 &vPosition)
    {
        CHARACTER::cCharacter *pOwner = (RetOwner() && RetOwner()->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
            ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
        PLAYER::cPlayer *pPlayer = pOwner->RetPlayer();
        vPosition = Fun_Runtime::Vec3();
        if (pPlayer)
        {
            cGameBase *pHitTarget = 0;
            if (static_cast<TGT::cPlayerTargeting *>(pPlayer->RetCharacter()->RetTargeting())->DoTargetingTrace(&vPosition, &pHitTarget, 0)
                && pHitTarget->IsA(*PHYSICS::cBody::ms_pcBodyClass))
                return pHitTarget->IsA(*PHYSICS::cBody::ms_pcBodyClass) ? static_cast<PHYSICS::cBody *>(pHitTarget) : 0;
            vPosition = pOwner->RetScriptPosition()
                + pOwner->RetTransform().GetAt() * static_cast<cSucknBlowGunPrototype *>(m_pPrototype)->RetRange();
        }
        return 0;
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
