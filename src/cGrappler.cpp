// src/cGrappler.cpp
//
// Class: cGrappler (namespace: unknown). The address range and the evidence for it are in config/splits.txt; the class is
// not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone. The open functions:
//     py -I tools/cd2.py tasks src/cGrappler.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "gom/manager.h"
#include "gom/proto_registrar.h"
#include "gom/tSpawnArgs.h"
#include "fun_runtime/inheritance_registrar.h"
#include "rws/classfactory.h"
#include "Input/cControlInput.h"
#include "Input/cGameControlManager.h"
#include "Input/InputInitialisation.h"
#include "PHYSICS/cCustomMaterial.h"
#include "PHYSICS/cDynamicBody.h"
#include "PHYSICS/cRaycast.h"
#include "unknown/cGrapplerPrototype.h"
#include "unknown/cGrappler.h"
#include "cd2/memory.h"
#include <new>

namespace unknown
{
    const Fun_Runtime::cClass &cGrappler::RetClass() const
    {
        return *ms_pcGrapplerClass;
    }

    bool cGrappler::IsA(const Fun_Runtime::cClass &testClass) const
    {
        return ms_pcGrapplerClass->IsA(testClass);
    }

    RWS::CAttributeHandler *cGrappler::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cGrapplerPrototype(packet);
    }

    const char *cGrappler::RetClassName() const
    {
        return "cGrappler";
    }

    RWS::CAttributeHandler *cGrappler::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) cGrappler(prototype);
        return 0;
    }

    Fun_Runtime::RetVal cGrapplerPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

// CD2 built the code from here on without optimization: from StaticCreateClass (0x82631B40) every function stores its
// arguments and temporaries to the stack and loads them back, while the functions above and the header constants'
// initializers are optimized. Only this directive between the two halves gives both (A/B: normal flags break this half,
// /Od for the whole file the other).
#pragma optimize("", off)

    Fun_Runtime::cClass &cGrappler::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cGrapplerClass = new Fun_Runtime::cClass(0x27417, "cGrappler", 0xA50);
        return *cGrapplerClass;
    }

    cGrappler::cGrappler(GOM::cObjectPrototype *pPrototype)
    {
        m_Bolt.m_pBolt = 0;
        m_Bolt.m_bAttached = false;
        m_eState = STATE_Idle;
    }

    void cGrappler::TickUpdate(float fDeltaTime)
    {
        cCWWeapon::TickUpdate(fDeltaTime);
        switch (m_eState)
        {
        case STATE_Idle:
            break;
        case STATE_BoltAttached:
            TickBoltAttached(fDeltaTime);
            break;
        case STATE_BoltFlying:
            TickBoltFlying(fDeltaTime);
            break;
        case STATE_PullOwner:
            TickPullOwner(fDeltaTime);
            break;
        case STATE_PullObject:
            TickPullObject(fDeltaTime);
            break;
        case STATE_Release:
            TickRelease(fDeltaTime);
            break;
        }
    }

    void cGrappler::SetState(eState eNewState)
    {
        OnLeaveState(eNewState);
        StoreState(eNewState);
        OnEnterState(eNewState);
    }

    void cGrappler::OnLeaveState(eState)
    {
    }

    void cGrappler::StoreState(eState eNewState)
    {
        m_eState = eNewState;
    }

    void cGrappler::OnEnterState(eState)
    {
        m_fStateTime = 0.0f;
    }

    void cGrappler::ReleaseBolt()
    {
        if (m_Bolt.m_pBolt)
        {
            CHARACTER::cCharacter *pCharacter = (m_Bolt.m_pBolt->RetAttachedObject()
                && m_Bolt.m_pBolt->RetAttachedObject()->IsA(CHARACTER::cCharacter::StaticRetClass()))
                ? static_cast<CHARACTER::cCharacter *>(m_Bolt.m_pBolt->RetAttachedObject()) : 0;
            if (!pCharacter)
                pCharacter = m_Bolt.m_pBolt->RetAttachedCharacter();
        }
        m_Bolt.m_pBolt = 0;
        m_Bolt.m_bAttached = false;
    }

    void cGrappler::TickRelease(float)
    {
        ReleaseBolt();
        SetState(STATE_Idle);
    }

    void cGrappler::TickBoltFlying(float fDeltaTime)
    {
        if (m_Bolt.m_pBolt)
        {
            // Every cast of the owner here compares IsA's result as an unsigned number (cmplwi), every cast of another
            // object as a bool (cmpwi). Unoptimized code keeps the difference, and only an unsigned operand gives it.
            CHARACTER::cCharacter *pOwnerCharacter = (RetOwner()
                && RetOwner()->IsA(CHARACTER::cCharacter::StaticRetClass()) != 0u)
                ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
            Fun_Runtime::Vec3 vStart = m_Bolt.m_pBolt->RetScriptPosition();
            Fun_Runtime::Vec3 vEnd = vStart + m_Bolt.m_vVelocity * fDeltaTime;
            unsigned int nFilter = 0x297EDBD7;
            PHYSICS::tRayCastResult hitResult;
            PHYSICS::cCustomMaterial hitMaterial;
            bool bHitSomething = PHYSICS::cRayCast::CastRayFilterInfo(vStart, vEnd, nFilter, &hitResult, 0, pOwnerCharacter, &hitMaterial);
            if (bHitSomething)
            {
                if (hitResult.pBody)
                {
                    CHARACTER::cCharacter *pHitCharacter = (hitResult.pBody
                        && hitResult.pBody->IsA(CHARACTER::cCharacter::StaticRetClass()))
                        ? static_cast<CHARACTER::cCharacter *>(hitResult.pBody) : 0;
                    if (pHitCharacter && IsAlive())
                        pHitCharacter->Kill(pHitCharacter->RetController());
                    Fun_Runtime::Vec3 vDirection = vEnd - vStart;
                    vDirection.Normalize();
                    Fun_Runtime::Vec3 vHit = vStart + hitResult.fMinDist * vDirection;
                    m_Bolt.m_pBolt->ForcePosition(vHit);
                    Fun_Runtime::Mtx mtxBoltTransform = m_Bolt.m_pBolt->RetTransform();
                    m_Bolt.m_pBolt->Attatch(hitResult.pBody, mtxBoltTransform, vHit, 0, 0, 0);
                    m_Bolt.m_bAttached = true;
                    SetState(STATE_BoltAttached);
                }
            }
            else
            {
                m_Bolt.m_pBolt->ForcePosition(vEnd);
                m_Bolt.m_pBolt->ForceLinearVelocity(Fun_Runtime::ZeroVec);
            }
        }
        else
        {
            SetState(STATE_Idle);
        }
    }

    void cGrappler::TickBoltAttached(float)
    {
        if (!m_Bolt.m_pBolt)
        {
            SetState(STATE_Idle);
            return;
        }
        CHARACTER::cCharacter *pOwner = (RetOwner()
            && RetOwner()->IsA(CHARACTER::cCharacter::StaticRetClass()) != 0u)
            ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
        if (pOwner && !pOwner->IsOnGround())
        {
            SetState(STATE_PullOwner);
            return;
        }
        Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
        if (pController)
        {
            int nInput = pController->RetActionInput(GA_CHARACTER_MOVE_FB).RetAs_Int8();
            if (nInput > 32)
                SetState(STATE_PullOwner);
            else if (nInput < -32)
                SetState(STATE_PullObject);
        }
    }

    void cGrappler::TickPullOwner(float)
    {
        if (!m_Bolt.m_pBolt)
        {
            SetState(STATE_Idle);
            return;
        }
        CHARACTER::cCharacter *pOwnerCharacter = (RetOwner()
            && RetOwner()->IsA(CHARACTER::cCharacter::StaticRetClass()) != 0u)
            ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
        if (pOwnerCharacter)
        {
            Fun_Runtime::Vec3 vOwnerScriptPosition = RetOwnerCharacter()->RetScriptPosition();
            Fun_Runtime::Vec3 vBoltPosition = m_Bolt.m_pBolt->RetScriptPosition();
            Fun_Runtime::Vec3 vDirection = vBoltPosition - vOwnerScriptPosition;
            float fDistance = Fun_Runtime::Length(vDirection);
            if (fDistance < 9.0f)
            {
                ReleaseBolt();
                SetState(STATE_Idle);
            }
            else
            {
                vDirection.Normalize();
                vDirection.y *= 0.7f;
                pOwnerCharacter->SetEffectsVelocity(60.0f * vDirection);
            }
        }
        else
        {
            SetState(STATE_Idle);
        }
    }

    void cGrappler::TickPullObject(float fDeltaTime)
    {
        m_fStateTime += fDeltaTime;
        if (m_fStateTime > 0.5f)
            SetState(STATE_Release);
        if (!m_Bolt.m_pBolt)
        {
            SetState(STATE_Idle);
            return;
        }
        CHARACTER::cCharacter *pOwnerCharacter = (RetOwner()
            && RetOwner()->IsA(CHARACTER::cCharacter::StaticRetClass()) != 0u)
            ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
        if (pOwnerCharacter)
        {
            CHARACTER::cCharacter *pTarget = m_Bolt.m_pBolt->RetAttachedCharacter();
            if (!pTarget)
            {
                cGameBase *pObject = m_Bolt.m_pBolt->RetAttachedObject();
                pTarget = (pObject && pObject->IsA(CHARACTER::cCharacter::StaticRetClass()))
                    ? static_cast<CHARACTER::cCharacter *>(pObject) : 0;
            }
            if (pTarget)
            {
                Fun_Runtime::Vec3 vOwnerScriptPosition = pOwnerCharacter->RetScriptPosition();
                Fun_Runtime::Vec3 vBoltPosition = m_Bolt.m_pBolt->RetScriptPosition();
                Fun_Runtime::Vec3 vDir = vOwnerScriptPosition - vBoltPosition;
                float fDistance = Fun_Runtime::Length(vDir);
                if (fDistance < 1.0f)
                {
                    m_Bolt.m_pBolt = 0;
                    m_Bolt.m_bAttached = false;
                }
                else
                {
                    vDir.Normalize();
                    vDir.y *= 1.1f;
                    Fun_Runtime::Vec3 vImpulse = 6000.0f * fDeltaTime * vDir;
                    pTarget->ApplyLinearImpulse(vImpulse);
                }
            }
            else
            {
                cGameBase *pGrappledObject = m_Bolt.m_pBolt->RetAttachedObject();
                PHYSICS::cDynamicBody *pBody = (pGrappledObject && pGrappledObject->IsA(PHYSICS::cDynamicBody::StaticRetClass()))
                    ? static_cast<PHYSICS::cDynamicBody *>(pGrappledObject) : 0;
                if (pBody)
                {
                    Fun_Runtime::Vec3 vOwnerScriptPosition = pOwnerCharacter->RetScriptPosition();
                    Fun_Runtime::Vec3 vBoltPosition = m_Bolt.m_pBolt->RetScriptPosition();
                    Fun_Runtime::Vec3 vDir = vOwnerScriptPosition - vBoltPosition;
                    float fAcceleration = 60.0f;
                    float fMass = pBody->RetMass();
                    float fForce = fMass * 60.0f;
                    vDir.Normalize();
                    Fun_Runtime::Vec3 vForceVector = vDir * fForce;
                    if (m_fStateTime < 0.3f)
                    {
                        float fLift = fMass * fAcceleration;
                        vForceVector.y += fLift;
                    }
                    pBody->ApplyForce(fDeltaTime, vForceVector, vBoltPosition);
                }
                else
                {
                    SetState(STATE_Release);
                }
            }
        }
        else
        {
            SetState(STATE_Idle);
        }
    }

    bool cGrappler::BeginAttack()
    {
        if (cCWWeapon::BeginAttack())
        {
            m_Bolt.m_pBolt = SpawnBolt();
            m_Bolt.m_bAttached = false;
            m_Bolt.m_vVelocity = 300.0f * m_Bolt.m_pBolt->RetTransform().GetAt();
            SetState(STATE_BoltFlying);
            return true;
        }
        return false;
    }

    Equip::cHarpoonBolt *cGrappler::SpawnBolt()
    {
        Equip::cHarpoonBolt *pBolt = 0;
        // CD2 keeps the cast owner in a local of its own (frame offset 0xB0) and never reads it; unoptimized code stores
        // every local, so the bytes prove it. An approved exception to R17 (tools/cd2.py LINE_EXCEPTIONS).
        CHARACTER::cCharacter *pOwnerCharacter = (RetOwner()
            && RetOwner()->IsA(CHARACTER::cCharacter::StaticRetClass()) != 0u)
            ? static_cast<CHARACTER::cCharacter *>(RetOwner()) : 0;
        Fun_Runtime::Vec3 vAttackPoint;
        if (GetTargetAttackPoint(vAttackPoint))
        {
            Fun_Runtime::Vec3 vMuzzlePosition = m_mtxRealMuzzleTransform.GetPos();
            float fAccuracy = 0.0f;
            Fun_Runtime::Vec3 vDirection = RetAttackVector(vMuzzlePosition, vAttackPoint, fAccuracy);
            Fun_Runtime::Mtx mtxLaunch;
            mtxLaunch.SetAt(vDirection);
            // An OldVec3: the constructor CD2 calls (0x823CDCA8) stores three floats and no fourth word.
            Fun_Runtime::OldVec3 vTempRight(-vDirection.z, vDirection.x, vDirection.y);
            Fun_Runtime::Vec3 vUp = Fun_Runtime::Vec3(
                Fun_Runtime::CrossProduct(reinterpret_cast<const Fun_Runtime::Vec3 &>(vTempRight), vDirection));
            vUp.Normalize();
            Fun_Runtime::Vec3 vRight = Fun_Runtime::Vec3(Fun_Runtime::CrossProduct(vUp, vDirection));
            vRight.Normalize();
            mtxLaunch.SetUp(vUp);
            mtxLaunch.SetRight(vRight);
            mtxLaunch.SetPos(vMuzzlePosition);
            pBolt = static_cast<Equip::cHarpoonBolt *>(GOM::SpawnByPrototypeName(Equip::cHarpoonBolt::StaticRetClass(),
                "WEPGAD01_Harpoon_BoltRender", mtxLaunch, 0, false, 0, 0, 1, 0.0f, 0, false));
        }
        return pBolt;
    }

    bool cGrappler::InitiateReload()
    {
        m_Bolt.m_pBolt = 0;
        m_Bolt.m_bAttached = false;
        SetState(STATE_Idle);
        return cCWWeapon::InitiateReload();
    }

    cGrapplerPrototype::cGrapplerPrototype(const RWS::CAttributePacket &packet)
        : Equip::cCWWeapon::cCWWeaponPrototype(packet)
    {
    }

    void cGrapplerPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cCWWeaponPrototype::HandleAttributes(packet);
    }

    const Fun_Runtime::cClass *cGrappler::ms_pcGrapplerClass = &cGrappler::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cGrapplercCWWeaponInheritRegistrar(
        cGrappler::StaticCreateClass(), Equip::cCWWeapon::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cGrapplerRegistrar("cGrappler", cGrappler::MakeNew, 0xA50, false);

    static GOM::cProtoRegistrar cGrapplerSpawningRegistrar(cGrappler::StaticCreateClass(), cGrappler::SpawnFromPrototype);
}
