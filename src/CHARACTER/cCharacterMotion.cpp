// Script registrar source ownership: CD2 initializer 0x82FAE158 names cCharacterMotion,
// and cleanup 0x8303CFB0 destroys the same descriptor. Shared interface names are ours.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "CHARACTER/cCharacterMotion.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "fun_runtime/retval.h"

namespace CHARACTER
{
    static Fun_Runtime::cScriptTypeRegistrar<cCharacterMotion> cCharacterMotionScriptRegistrar(
        "cCharacterMotion", "cNetDynamicBody");

    Fun_Runtime::cClass &cCharacterMotion::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x640, "cCharacterMotion", 0x11F0);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cCharacterMotion::ms_pcCharacterMotionClass = &cCharacterMotion::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cCharacterMotioncNetDynamicBodyInheritRegistrar(
        cCharacterMotion::StaticCreateClass(), PHYSICS::cNetDynamicBody::StaticCreateClass());

    const Fun_Runtime::cClass &cCharacterMotion::RetClass() const
    {
        return *ms_pcCharacterMotionClass;
    }

    const Fun_Runtime::cScriptTypeRegistration *cCharacterMotion::RetScriptTypeRegistration() const
    {
        return &cCharacterMotionScriptRegistrar;
    }

    float cCharacterMotion::vf335() const
    {
        return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1;
    }

    // CD2 and RuffKing (0x82518588) both test the blending flag a second time after the carry test, with the true
    // return between the two tests: keep the separate ifs.
    bool cCharacterMotion::IsUsingRagdollPosition() const
    {
        if (IsUsingRagdoll())
        {
            if (m_pRagdoll->m_bUsingBlending)
            {
                if (m_pRagdoll->m_bCarry)
                    return true;
            }
            if (!m_pRagdoll->m_bUsingBlending)
                return true;
        }
        return false;
    }

    float cCharacterMotion::vf188()
    {
        return m_fHeading;
    }

    void cCharacterMotion::vf319(Fun_Runtime::Vec3 &position) const
    {
        m_pPhantom->GetPositionPhantom(position);
    }

    void cCharacterMotion::SetEffectsVelocity(const Fun_Runtime::Vec3 &velocity)
    {
        if (m_pRagdoll)
        {
            bool bUsingRagdollNotBlending = m_pRagdoll->m_bUsingRagdoll && !m_pRagdoll->m_bUsingBlending;
            if (bUsingRagdollNotBlending)
                return;
        }
        m_pPhantom->SetEffectsVelocity(velocity);
    }

    void cCharacterMotion::AddEffectsVelocity(const Fun_Runtime::Vec3 &velocity)
    {
        if (m_pRagdoll)
        {
            bool bUsingRagdollNotBlending = m_pRagdoll->m_bUsingRagdoll && !m_pRagdoll->m_bUsingBlending;
            if (bUsingRagdollNotBlending)
                return;
        }
        m_pPhantom->AddEffectsVelocity(velocity);
    }

    float cCharacterMotion::RetEffectsYVelocity()
    {
        if (m_pRagdoll)
        {
            bool bUsingRagdollNotBlending = m_pRagdoll->m_bUsingRagdoll && !m_pRagdoll->m_bUsingBlending;
            if (bUsingRagdollNotBlending)
                return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        }
        return m_pPhantom->RetEffectsYVelocity();
    }

    void cCharacterMotion::cCharacterMotionPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        PHYSICS::cDynamicBody::cDynamicBodyPrototype::HandleAttributes(packet);
    }

    Fun_Runtime::RetVal cCharacterMotion::cCharacterMotionPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
