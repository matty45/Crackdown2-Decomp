// src/PHYSICS/cBody.cpp
//
// Class: cBody (namespace: PHYSICS). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cBody.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Physics/cBody.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/PHYSICS/cBody.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "gom/proto_registrar.h"
#include "PHYSICS/cDynamicBody.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/game_base.h"
#include "rws/classfactory.h"
#include "PHYSICS/cBody.h"
#include "PHYSICS/cColData.h"
#include "Havok/hkRigidBody.h"
#include "Havok/hkAabb.h"
#include "Havok/hkVector4.h"
#include "PHYSICS/PhysicsConversions.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"

namespace PHYSICS
{
    const Fun_Runtime::cClass *cBody::ms_pcBodyClass = &cBody::StaticCreateClass();

    const Fun_Runtime::cClass &cBody::RetClass() const
    {
        return *ms_pcBodyClass;
    }

    bool cBody::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcBodyClass->IsA(c);
    }

    Fun_Runtime::cClass &cBody::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cBodyClass = new Fun_Runtime::cClass(0x63C, "cBody", 0x250);
        return *cBodyClass;
    }

    static RWS::CClassFactory::CRegistrar cBodyRegistrar(
        "cBody", cBody::MakeNew, 0x250, false);

    // CD2 0x82FDF610: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cBodycGameBaseInheritRegistrar(
        PHYSICS::cBody::StaticCreateClass(), cGameBase::StaticCreateClass());

    // CD2 0x82FDF678: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cBodycDebugPageHandlerInheritRegistrar(
        PHYSICS::cBody::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());

    // CD2 0x82FDF730: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cBodySpawningRegistrar(
        cBody::StaticCreateClass(), cBody::SpawnFromPrototype);

    const char *cBody::RetClassName() const
    {
        return "cBody";
    }

    cBody::~cBody()
    {
    }

    RWS::CAttributeHandler *cBody::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cBodyPrototype(packet);
    }

    Fun_Runtime::RetVal cBody::Init(GOM::cObjectPrototype *pPrototype)
    {
        if (cGameBase::Init(pPrototype) != Ret_OK)
            return Ret_FAIL;
        m_pRigidBody = 0;
        m_pMyWorld = 0;
        m_bSleeping = false;
        m_bSuspended = false;
        m_fSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_fLastSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_nActivationType = 0;
        m_bHasBeenNearLocalPlayer = false;
        m_CollisionListener.Init(this);
        return Ret_OK;
    }

    Fun_Runtime::RetVal cBody::Init(const RWS::CAttributePacket &attr)
    {
        cGameBase::Init(attr);
        m_pRigidBody = 0;
        m_pMyWorld = 0;
        m_fSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_fLastSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_nActivationType = 0;
        m_bHasBeenNearLocalPlayer = false;
        return Ret_OK;
    }

    Fun_Runtime::RetVal cBody::Term()
    {
        cGameBase::Term();
        return Ret_OK;
    }

    Fun_Runtime::RetVal cBody::Reinitialise(const Fun_Runtime::Mtx &mTransform)
    {
        m_fSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_fLastSpeed = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_nActivationType = 0;
        m_bHasBeenNearLocalPlayer = false;
        return cGameBase::Reinitialise(mTransform);
    }

    Fun_Runtime::RetVal cBody::TermForReuse()
    {
        m_bSuspended = false;
        cGameBase::TermForReuse();
        return Ret_OK;
    }

    void cBody::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        cGameBase::HandleAttributes(attr);
    }

    // CD2 0x82683EE8 converts the maximum first and stores both at the end: the two are arguments of one call.
    void cBody::GetLocalAABB(hkAabb *pAABBox) const
    {
        const Fun_Runtime::tAABB &localAABB = m_pPrototype->m_LocalAABB;
        hkVector4 vMin;
        hkVector4 vMax;
        *pAABBox = hkAabb(Vec3TohkVector4(localAABB.vecMin, vMin), Vec3TohkVector4(localAABB.vecMax, vMax));
    }

    void cBody::GetAIWorldAABB(hkAabb *bounds)
    {
        GetWorldAABB(bounds);
    }

    // RuffKing's ForcePositionHK converts the vector to a Vec3 (hkVector4ToVec3) before setting the position; CD2
    // likewise reads all three components before storing any.
    void cBody::ForcePosition(hkVector4 &Pos)
    {
        if (m_pRigidBody)
        {
            m_pRigidBody->setPosition(Pos);
        }
        else
        {
            m_Transform.SetPos(Fun_Runtime::Vec3(Pos.getQuad().x, Pos.getQuad().y, Pos.getQuad().z));
        }
    }

    bool cBody::EnterPhysicalState()
    {
        if (m_nNGBFlags & 1)
            return true;
        if (cNonGameBase::EnterPhysicalState())
        {
            if (IsValidCollisionData())
            {
                CreateHavokPhysics();
                return true;
            }
        }
        m_nNGBFlags |= 1;
        return false;
    }

    bool cBody::IsUpsideDown()
    {
        Fun_Runtime::Vec3 vUp = RetTransform().GetUp();
        if (vUp.y < 0.5f)
            return true;
        return false;
    }

    hkCollidableQualityType cBody::RetCollidableQuality(hkMotion::MotionType motionType)
    {
        if (motionType == hkMotion::MOTION_FIXED)
            return HK_COLLIDABLE_QUALITY_FIXED;
        if (motionType == hkMotion::MOTION_KEYFRAMED)
            return HK_COLLIDABLE_QUALITY_KEYFRAMED;
        return HK_COLLIDABLE_QUALITY_MOVING;
    }

    void cBody::cBodyPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cGameBase::cGameBasePrototype::HandleAttributes(packet);
    }

    bool cBody::cBodyPrototype::IsValidCollisionData()
    {
        if (!m_pCollisionData)
            return false;
        return m_pCollisionData->m_pEnvData != 0;
    }

    RWS::CAttributeHandler *cBody::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cBody;
        return 0;
    }

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cBody> cBodyScriptRegistrar(
        "cBody", "cGameBase");
}
