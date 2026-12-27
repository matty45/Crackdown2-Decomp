// src/Prop/cProp.cpp
//
// Class: cProp (namespace: Prop). Set up automatically: no function is matched yet. The address range and the evidence
// for it are in config/splits.txt; RuffKing's object for it is cProp.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Props/cProp.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Prop/cProp.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "Prop/cProp.h"
#include "fun_runtime/string.h"
#include "Prop/cTurretBase.h"
#include "UI/Map.h"
#include "Activity/cSpawnPointBase.h"
#include "Activity/cSpawnPointContainer.h"
#include "Activity/cGlobalLightPropSpawnPoint.h"
#include "rws/classfactory.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/proto_registrar.h"
#include "cd2/memory.h"
#include <new>
#include "Equip/cCWSatchelCharge.h"
#include "AI/cDynamicObstacle.h"
#include "AI/cPropSoundEvent.h"
#include "ExplosionManager/cExplosive.h"
#include "ExplosionManager/cExplosionManager.h"
#include "Trigger/cTriggerManager.h"
#include "Havok/hkRigidBody.h"
#include "GameRenderer/cLODClump.h"
#include "PLAYER/cPlayer.h"
#include "Vehicle/cVehicle.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cGlobalLight.h"
#include "rws/time.h"
#include "fun_runtime/randgen.h"
#include "Damage/cDamage.h"
#include "Havok/hkAabb.h"
#include "PHYSICS/PhysicsConversions.h"
#include "fun_runtime/aabb.h"
#include "network/NetObjectID.h"
#include "VFX/cGlobalLightManager.h"
#include "VFX/cVFXPriorityTable.h"
#include "VFX/cParticleEffectManager.h"
#include "network/cReplicationManager.h"

namespace Prop
{
    RWS::CAttributeHandler *cProp::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cPropPrototype(packet);
    }

    const char *cProp::RetClassName() const
    {
        return "cProp";
    }

    // CD2 0x82FF5298 registers the prototype factory 0x82729378 for a 0xE30-byte cProp.
    static RWS::CClassFactory::CRegistrar cPropRegistrar(
        "cProp", cProp::MakeNew, 0xE30, false);

    static GOM::cProtoRegistrar cPropSpawningRegistrar(
        cProp::StaticCreateClass(), cProp::SpawnFromPrototype);

    // CD2 script-type registration names this child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cProp> cPropScriptRegistrar(
        "cProp", "cDynamicBody");

    RWS::CAttributeHandler *cProp::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cProp(pPrototype);
        return 0;
    }

}

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cPropSoundEvent::RetScriptTypeRegistration() const
    {
        return &g_cPropSoundEvent;
    }
}

namespace Prop
{
    Fun_Runtime::cClass &cProp::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x2, "cProp", 0xE30);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cProp::ms_pcPropClass = &cProp::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cPropcNetDynamicBodyInheritRegistrar(
        cProp::StaticCreateClass(), PHYSICS::cNetDynamicBody::StaticCreateClass());
}

namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<Prop::cProp>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("SetVelocity", &Prop::cProp::ForceSetVelocity));
    }
}

namespace Prop
{

    const Fun_Runtime::cClass &cProp::RetClass() const
    {
        return *ms_pcPropClass;
    }

    bool cProp::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPropClass->IsA(c);
    }

    cProp::~cProp()
    {
    }

    void cProp::OnEnterNetRoleAuthority(etNetRole)
    {
        DoDynamicPropCoverInvalidation();
    }

    void cProp::OnEnterNetRoleSimulated(etNetRole)
    {
        DoDynamicPropCoverInvalidation();
    }

    bool cProp::CheckForReplicationActivation()
    {
        return m_bAllowNetworking && vf330();
    }

    bool cProp::ShouldHaveObjectPathPhantom()
    {
        if (RetPropPrototype()->m_bHasPathPhantom)
            return PHYSICS::cDynamicBody::ShouldHaveObjectPathPhantom();
        return false;
    }

    // CD2 0x8236AB10: removes the prop's HUD registration; OnSpawnedAsFragment calls it when m_bRegisteredWithHUD.
    void Ext_8236AB10(cGameBase *pObject);

    void cProp::OnSpawnedAsFragment(cGameBase *pParent)
    {
        Breakoff(true);
        SetExplosive(false);
        m_bHudExplosive = false;
        m_bHudDestructible = false;
        m_bMissionCritical = false;
        if (m_bRegisteredObjectType)
        {
            m_bRegisteredObjectType = false;
            UI::Map::RemoveMarker(UI::Map::eMarkerType_Equipment, this);
        }
        if (m_bRegisteredWithHUD)
            Ext_8236AB10(this);
        m_pTargetFrame = cFrame();
    }

    void cProp::ResetHavokPhysics()
    {
        hkRigidBody *pRB = Ret_pRB();
        if (pRB->getMotionType() == hkMotion::MOTION_KEYFRAMED)
        {
            const hkTransform &oldTransform = pRB->getTransform();
            hkTransform transform;
            transform = oldTransform;
            DeleteHavokPhysics();
            CreateHavokPhysics();
            pRB = Ret_pRB();
            pRB->setMotionType(hkMotion::MOTION_KEYFRAMED, 1, 0);
            pRB->setTransform(transform);
        }
        else
        {
            DeleteHavokPhysics();
            CreateHavokPhysics();
        }
    }

    void cProp::Breakoff(bool bForce)
    {
        if (!bForce && m_nMotionType != eMT_FIXEDUNTILBROKEN)
            return;
        SetMotion(eMT_DYNAMIC);
        ActivateBody();
        vf338();
    }

    void cProp::SetMotion(eMotionType nMotionType)
    {
        const tPropMotionDesc &desc = s_aPropMotionDesc[nMotionType];
        m_nMotionType = nMotionType;
        if (IsInPhysicalState() && m_pRigidBody->getMotionType() != desc.nMotionType)
        {
            m_pRigidBody->setMotionType(desc.nMotionType, 1, 0);
            m_pRigidBody->activate();
        }
    }

    void cProp::TurnOffLights()
    {
        for (int i = 0; i < 5; ++i)
        {
            if (m_apAttachedLights[i])
                m_apAttachedLights[i]->SetMode(0);
        }
        if (IsGlobalLightProp())
            m_pGlobalLightSpawnPoint->TurnOffLights();
    }

    void cProp::vf338()
    {
        if (RetSpawner())
            RetSpawner()->SetDamaged(true);
        if (m_pDynamicObstacle)
            m_pDynamicObstacle->SetDimensions(this);
        TurnOffLights();
        UnAttachEffects(4);
        bool bRegistered = m_bRegisteredObjectType;
        m_nTurnOffVFXFlags |= 4;
        if (bRegistered)
        {
            m_bRegisteredObjectType = false;
            UI::Map::RemoveMarker(UI::Map::eMarkerType_Equipment, this);
        }
    }

    void cProp::ApplyFirearmsDamageEffect(Damage::cDamage &Damage)
    {
        hkRigidBody *pRB = Ret_pRB();
        if (pRB && pRB->getMotionType() != hkMotion::MOTION_KEYFRAMED)
        {
            m_PropAudio.PostImpactEvent(pRB->getMassInv() * Damage.RetForceLength());
            ApplyPointImpulse(Damage.RetForce(), Damage.RetLocation());
        }
    }

    void cProp::ApplyFightingDamageEffect(Damage::cDamage &Damage)
    {
        if (Damage.RetAttacker())
            ApplyPointImpulse(Damage.RetForce(), Damage.RetLocation());
    }

    void cProp::ApplyBlastDamageEffect(Damage::cDamage &Damage, bool bExplosive)
    {
        hkRigidBody *pRB = Ret_pRB();
        if (pRB && pRB->getMotionType() != hkMotion::MOTION_KEYFRAMED)
        {
            float fForce = Damage.RetForceLength();
            float fDivisor = 50.0f;
            if (bExplosive && m_pExplosive && m_bInitialExplosionImpulse)
            {
                m_bInitialExplosionImpulse = false;
                fDivisor = 20.0f;
            }
            ApplyPointImpulse(Damage.RetDirection() * (RetMass() * (fForce / fDivisor)), Damage.RetLocation());
        }
        if (RetPropPrototype()->m_bCanBeOnFire && bExplosive && ms_Randomiser.Rand(3) == 0)
        {
            float fDuration = ms_Randomiser.FRand(8.0f, 16.0f);
            SetOnFire(Damage.RetInstigator(), Damage.RetAttacker(), Damage.RetDamageActivationType(), true, fDuration);
        }
    }

    void cProp::ApplyUVLightDamageEffect(Damage::cDamage &Damage)
    {
        if (Damage.RetDamageSubType() == Damage::eDamageSubType_Explosion
            || Damage.RetDamageSubType() == Damage::eDamageSubType_UVExplosion)
            ApplyBlastDamageEffect(Damage, false);
        else
            ApplyPointImpulse(Damage.RetForce(), Damage.RetLocation());
    }

    void cProp::EnterGhostState()
    {
        if (m_nMotionType == eMT_FIXEDUNTILBROKEN)
            Breakoff(false);
        cDynamicBody::EnterGhostState();
    }

    void cProp::ProcessTermMsg(unsigned int nID, unsigned int nNodeID, bool bForceDelete)
    {
        cProp *pProp = GetPropDirectFromID(nID);
        if (!pProp && bForceDelete)
        {
            Activity::cSpawnPointBase *pSpawnPoint = Activity::g_pSpawnPointContainer->FindSpawnPointByID(nID);
            if (pSpawnPoint && pSpawnPoint->RetSpawnedObject())
                pProp = pSpawnPoint->RetSpawnedObject()->IsA(*ms_pcPropClass) ? static_cast<cProp *>(pSpawnPoint->RetSpawnedObject()) : 0;
        }
        if (pProp)
        {
            pProp->SetDeletingReason(2);
            pProp->ProcessDynamicObjectTerm(nNodeID, bForceDelete);
        }
    }

    void cProp::ForceSetVelocity(Fun_Runtime::OldVec3 v)
    {
        Fun_Runtime::OldVec3 local(v.x, v.y, v.z);
        ForceLinearVelocity(local);
    }

    bool cProp::vf280(const Fun_Runtime::Vec3 &vecPos)
    {
        if (m_pExplosive)
            return ExplosionManager::Ext_823B8418(m_pExplosive, RetPosition(), vecPos);
        else
            return false;
    }

    void cProp::SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying)
    {
        if (pCarrying == PLAYER::cPlayer::RetLocalPlayerCharacter())
            m_bFlagForOwnershipChange = true;
        PHYSICS::cNetDynamicBody::SetCarriedByCharacter(pCarrying);
    }

    void cProp::OnDetachSatchelCharge(Equip::cCWSatchelCharge *pSatchel)
    {
        pSatchel->SetOwner(0);
    }

    void cProp::CreateHavokPhysics()
    {
        CreateBodyPhysics();
        m_pRigidBody->addCollisionListener(&m_ColDamageListener);
    }

    void cProp::DeleteHavokPhysics()
    {
        if (m_pRigidBody)
        {
            m_pRigidBody->removeCollisionListener(&m_ColDamageListener);
            DeleteBodyPhysics();
        }
    }

    Fun_Runtime::RetVal cProp::cPropPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    hkCollidableQualityType cProp::RetCollidableQuality(hkMotion::MotionType eMotionType)
    {
        if (eMotionType == hkMotion::MOTION_FIXED)
            return HK_COLLIDABLE_QUALITY_FIXED;
        return IsCritical() ? HK_COLLIDABLE_QUALITY_CRITICAL : HK_COLLIDABLE_QUALITY_MOVING;
    }

    void cProp::InitAttachedLights()
    {
        for (int i = 0; i < 5; ++i)
        {
            if (RetPropPrototype()->m_AttachedLightData[i].nLightType != -1)
            {
                char acName[20];
                Fun_Runtime::StringPrintf(acName, sizeof(acName), "_PROPLIGHT_%d", i);
                cFrame frame = FindPartialNamedFrame(acName, 0);
                if (frame.IsValid())
                {
                    VFX::cGlobalLightManager::InitOccludedLight(&m_apAttachedLights[i],
                        (char)RetPropPrototype()->m_AttachedLightData[i].nLightType);
                    if (m_apAttachedLights[i])
                    {
                        m_apAttachedLights[i]->SetParentFrame(frame);
                        m_apAttachedLights[i]->SetTransform(frame.RetGameTransform());
                        m_apAttachedLights[i]->SetMode(1);
                    }
                }
            }
        }
    }

    bool cProp::ShouldDisplayHealthBar()
    {
        return m_PropDamageManager.HasFragmentableParts() || m_pExplosive;
    }

    const char *cProp::RetName() const
    {
        return m_szName;
    }

    bool cProp::IsAIEntityOwner(Kaim::CEntity *pEntity)
    {
        return pEntity == m_pDynamicObstacle;
    }

    void cProp::TriggerEnterWater(float fWaterLevel)
    {
        PHYSICS::cNetDynamicBody::TriggerEnterWater(fWaterLevel);
        UnAttachEffects(2);
        m_nTurnOffVFXFlags |= 2;
    }

    void cProp::TriggerExitWater(float fWaterLevel)
    {
        PHYSICS::cNetDynamicBody::TriggerExitWater(fWaterLevel);
        UnAttachEffects(2);
        m_nTurnOffVFXFlags &= ~2;
    }

    void cProp::EventTriggerEndFire()
    {
        UnAttachEffect(&m_FireVFXHandle);
        UnAttachEffect(&m_RocketTrailVFXHandle);
    }

    // CD2 0x822C38D8: RuffKing's out-of-line copy of the inline AttachRocketTrailVFX, placed in the first object that
    // references it; the body reads this prop's prototype and rocket-trail handle.
    void Ext_822C38D8(cProp *pProp);

    void cProp::NotifyDetonation(cGameBase *pInstigator, CHARACTER::cCharacterInterface *pAttacker,
        unsigned char nActivationType)
    {
        if (m_pExplosive)
            Ext_822C38D8(this);
        if (m_pClump)
            m_pClump->m_fBurntFraction = 1.0f;
    }

    void cProp::SetExplosive(bool bSet)
    {
        if (bSet && !m_pExplosive)
        {
            ExplosionManager::cExplosionManager::RetExplosionManager()->GetExplosive(&m_pExplosive);
            if (m_pExplosive)
                m_pExplosive->Init(this, RetPropPrototype()->m_nExplosionLevel, true, this, false);
        }
        else if (!bSet && m_pExplosive)
        {
            ExplosionManager::cExplosionManager::RetExplosionManager()->ReturnExplosive(&m_pExplosive);
        }
    }

    bool cProp::CanExplode()
    {
        return m_pExplosive && m_pExplosive->IsLive();
    }

    bool cProp::AttachVFX(unsigned int nEffectID, tAttachedEffectParams &Params, tAttachedVFXHandle *pHandle)
    {
        if (nEffectID == -1 || (m_nTurnOffVFXFlags & Params.m_nTurnOffFlags) != 0)
            return false;

        // The first free slot, or the cullable effect of the lowest priority.
        int nLowest = 0;
        int i;
        for (i = 0; i < 6; ++i)
        {
            if (!m_vAttachedEffects[i].m_pInstance)
                break;
            if (m_vAttachedEffects[i].m_Params.m_bCullable
                && m_vAttachedEffects[i].m_Params.m_fPriotity < m_vAttachedEffects[nLowest].m_Params.m_fPriotity)
                nLowest = i;
        }
        if (i >= 6)
        {
            if (m_vAttachedEffects[nLowest].m_Params.m_fPriotity > Params.m_fPriotity)
                return false;
            m_vAttachedEffects[nLowest].Release();
            i = nLowest;
        }

        Fun_Runtime::Mtx matrix;
        if (Params.m_eAttachType == eAT_UseFrame && Params.m_Frame.IsValid())
        {
            matrix = Params.m_Offset * Params.m_Frame.RetWorldSpaceTransform();
        }
        else if (Params.m_eAttachType == eAT_UseParentOrientation)
        {
            matrix = Params.m_Offset * RetTransform();
        }
        else
        {
            matrix = Params.m_Offset;
            Fun_Runtime::Vec3 vOffset(Params.m_Offset.GetPos());
            vOffset = Fun_Runtime::TransVector(vOffset, RetTransform());
            matrix.SetPos(RetScriptPosition() + vOffset);
        }

        VFX::cParticleEffectManager::SpawnParticleEffect(nEffectID, &matrix, 0, &m_vAttachedEffects[i].m_pInstance,
            Params.m_fPriotity);
        if (!m_vAttachedEffects[i].m_pInstance)
            return false;
        m_vAttachedEffects[i].m_Params = Params;
        if (pHandle)
        {
            m_vAttachedEffects[i].pHandle = pHandle;
            pHandle->m_pAttachedEffect = &m_vAttachedEffects[i];
        }
        return true;
    }

    void cProp::SpawnH2HVFX()
    {
        if (!m_H2HVFXHandle.m_pAttachedEffect && m_H2HPointFrame.IsValid())
        {
            tAttachedEffectParams params;
            params.m_Frame = m_H2HPointFrame;
            params.m_eAttachType = eAT_UseFrame;
            params.m_fPriotity = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_PropVFX);
            params.m_bCullable = false;
            AttachVFX(RetPropPrototype()->m_nH2HVFXId, params, &m_H2HVFXHandle);
        }
    }

    void cProp::UnAttachEffects(unsigned char nTurnOffFlags)
    {
        for (int i = 0; i < 6; ++i)
        {
            bool bTurnOff = m_vAttachedEffects[i].m_Params.IsTurnedOffBy(nTurnOffFlags);
            if (m_vAttachedEffects[i].m_pInstance && bTurnOff)
            {
                m_vAttachedEffects[i].Release();
                return;
            }
        }
    }

    void tAttachedEffect::Release()
    {
        if (m_pInstance)
        {
            m_pInstance->StopEmitters();
            m_pInstance->SetAsOrphan();
            m_pInstance->Release();
            m_pInstance = 0;
        }
        if (pHandle)
            pHandle->OnReleased();
    }

    void tAttachedVFXPoint::OnReleased()
    {
        m_pAttachedEffect = 0;
        CalcRandRespawnTime();
    }

    void tAttachedVFXPoint::CalcRandRespawnTime()
    {
        static Fun_Runtime::cRandGen rand;
        cProp::cPropPrototype *proto = m_pProp->RetPropPrototype();
        cProp::cPropPrototype::tAttachedVFXData *data = &proto->m_AttachedVFXData[m_nIndex];
        if (data->m_bRandSpawn)
        {
            float r = (float)rand.Rand();
            float f = r * (data->m_fRandRespawnTimeMax - data->m_fRandRespawnTimeMin) * 0.000030518509f
                + data->m_fRandRespawnTimeMin;
            m_nRespawnTime = RWS::Time::RetGameTime() - (unsigned int)(f * -1000.0f);
        }
    }

    void tAttachedVFXPoint::CalcRandLifetime()
    {
        static Fun_Runtime::cRandGen rand;
        cProp::cPropPrototype *proto = m_pProp->RetPropPrototype();
        cProp::cPropPrototype::tAttachedVFXData *data = &proto->m_AttachedVFXData[m_nIndex];
        if (data->m_bRandSpawn)
        {
            float r = (float)rand.Rand();
            float f = r * (data->m_fRandLifetimeMax - data->m_fRandLifetimeMin) * 0.000030518509f
                + data->m_fRandLifetimeMin;
            m_nExpireTime = RWS::Time::RetGameTime() - (unsigned int)(f * -1000.0f);
        }
    }

    void tAttachedVFXPoint::Update()
    {
        cProp::cPropPrototype::tAttachedVFXData &data = m_pProp->RetPropPrototype()->m_AttachedVFXData[m_nIndex];
        if (data.m_nAttachedVFXId == -1)
            return;
        unsigned int nGameTime = RWS::Time::RetGameTime();
        if (m_nRespawnTime < nGameTime)
        {
            if (!m_pAttachedEffect)
            {
                if (data.m_fRandLifetimeMax > 0.0f)
                    CalcRandLifetime();
            }
            AttachVFX();
        }
        if (nGameTime > m_nExpireTime)
            m_pProp->UnAttachEffect(this);
    }

    void cProp::GetLocalAABB(Fun_Runtime::tAABB &OABB) const
    {
        hkAabb aabb;
        GetLocalAABB(&aabb);
        hkVector4ToVec3(aabb.m_min, OABB.vecMin);
        hkVector4ToVec3(aabb.m_max, OABB.vecMax);
    }

    void cProp::GetWorldAABB(Fun_Runtime::tAABB &AABB) const
    {
        hkAabb aabb;
        GetWorldAABB(&aabb);
        hkVector4ToVec3(aabb.m_min, AABB.vecMin);
        hkVector4ToVec3(aabb.m_max, AABB.vecMax);
    }

    float cProp::RetHardLockTargetDelay() const
    {
        return g_fPropHardLockTargetDelay;
    }

    void cProp::Detonate(bool bInstant)
    {
        if (RetNetRole() == eNR_None || RetNetRole() == eNR_Authority)
        {
            m_pExplosive->Detonate(this, RetActivator(), RetActivationType(), IsInRenderableState(), bInstant,
                IsInWater() ? ExplosionManager::eDT_Water : ExplosionManager::eDT_Explosion,
                Fun_Runtime::IdentityMtx);
        }
        else
            m_pExplosive->SetLive(false);
    }

    void cProp::ImpactAudio(float fDeltaVelocity)
    {
        if (m_PropAudio.IsRegistered())
            m_PropAudio.PostImpactEvent(fDeltaVelocity);
    }

    void cProp::ScrapeAudio(float fRelativeVelocity)
    {
        if (m_PropAudio.IsRegistered())
            m_PropAudio.ContinueScrapeNextUpdate(fRelativeVelocity);
    }

    void cProp::PickUpAudio()
    {
        if (m_PropAudio.IsRegistered())
            m_PropAudio.PostPickedUpEvent();
    }

    void cProp::WaterExitAudio(float fImpulseValue)
    {
        if (m_PropAudio.IsRegistered())
            m_PropAudio.PostWaterExitEvent(fImpulseValue);
    }

    void cProp::SpawnAttachedVFX()
    {
        cPropPrototype *pPrototype = RetPropPrototype();
        for (int i = 0; i < 2; ++i)
        {
            cPropPrototype::tAttachedVFXData &data = pPrototype->m_AttachedVFXData[i];
            if (data.m_nAttachedVFXId != -1)
            {
                if (data.m_bRandSpawn)
                    m_aVFXPointHandle[i].CalcRandRespawnTime();
                else
                    m_aVFXPointHandle[i].AttachVFX();
            }
        }
    }

    void cProp::ReleaseAttachedVFX(bool bReleaseNonCullable)
    {
        for (int i = 0; i < 6; ++i)
            m_vAttachedEffects[i].Release();
        if (m_pBreakOffVFX)
        {
            m_pBreakOffVFX->StopEmitters();
            m_pBreakOffVFX->SetAsOrphan();
            m_pBreakOffVFX->Release();
            m_pBreakOffVFX = 0;
        }
        if (m_pDestroyedVFX)
        {
            m_pDestroyedVFX->StopEmitters();
            m_pDestroyedVFX->SetAsOrphan();
            m_pDestroyedVFX->Release();
            m_pDestroyedVFX = 0;
        }
    }

    void cProp::SetPingedFieldStatesForNode(unsigned char nNodeID)
    {
        SetFieldStateForNode(nNodeID, sReplicatedField::WriteAlwaysOnce, 3);
    }

    void cProp::vf332(unsigned char nNodeID)
    {
        unsigned int nObjectID = RetUniqueID();
        if (nObjectID != 0 && nNodeID != 0xFF)
            Network::g_pReplicationManager->SendInitRequestPacket(nObjectID, 32, SNetworkHeader::eNDT_Prop, nNodeID, false, 0);
    }

    cProp *GetPropDirectFromID(unsigned int nID)
    {
        if (nID != 0xFFFFFFFF)
        {
            cProp *pProp = static_cast<cProp *>(CNetHashTable::NetObjectIDFind(nID, SNetworkHeader::eNDT_Prop));
            if (pProp)
                return pProp;
        }
        return 0;
    }

    void cPropDamageManager::Init(cProp *pProp)
    {
        m_pProp = pProp;
        m_DMManager.Init(pProp);
        m_FragmentManager.m_pProp = m_pProp;
    }
}
