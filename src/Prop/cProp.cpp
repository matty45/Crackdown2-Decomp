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
#include "Prop/cTurretBase.h"
#include "Activity/cSpawnPointBase.h"
#include "rws/classfactory.h"
#include "fun_runtime/script_type_registrar.h"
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
            RemoveObjectTypeRegistration(10, this);
        }
        if (m_bRegisteredWithHUD)
            Ext_8236AB10(this);
        m_pTargetFrame = cFrame();
    }

    void cProp::Breakoff(bool bForce)
    {
        if (!bForce && m_nMotionType != eMT_FIXEDUNTILBROKEN)
            return;
        SetMotion(eMT_DYNAMIC);
        vf169();
        vf338();
    }

    void cProp::vf338()
    {
        if (RetSpawner())
            RetSpawner()->SetDamaged(true);
        if (m_pDynamicObstacle)
            m_pDynamicObstacle->SetDimensions(this);
        vf326();
        UnAttachEffects(4);
        bool bRegistered = m_bRegisteredObjectType;
        m_nTurnOffVFXFlags |= 4;
        if (bRegistered)
        {
            m_bRegisteredObjectType = false;
            RemoveObjectTypeRegistration(10, this);
        }
    }

    void cProp::EnterGhostState()
    {
        if (m_nMotionType == eMT_FIXEDUNTILBROKEN)
            Breakoff(false);
        cDynamicBody::EnterGhostState();
    }

    void cProp::vf316(Fun_Runtime::OldVec3 v)
    {
        Fun_Runtime::OldVec3 local(v.x, v.y, v.z);
        vf109(local);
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

    float cProp::vf132()
    {
        return g_8373BB1C;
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
            Vehicle::Ext_82815260(nObjectID, 0x20, 4, nNodeID, 0, 0);
    }

    void cPropDamageManager::Init(cProp *pProp)
    {
        m_pProp = pProp;
        m_DMManager.Init(pProp);
        m_FragmentManager.m_pProp = m_pProp;
    }
}
