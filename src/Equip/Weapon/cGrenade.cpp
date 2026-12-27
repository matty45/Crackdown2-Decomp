// src/Equip/Weapon/cGrenade.cpp
//
// Class: cGrenade (namespace: Equip). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cGrenade.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Weapon/cGrenade.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Weapon/cGrenade.cpp

// CD2 0x82FCFF88: class descriptor and placement factory.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "Equip/cGrenade.h"
#include "AI/cGrenadeSoundEvent.h"
#include "CHARACTER/cCharacter.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/const_script_method.h"
#include "rws/classfactory.h"

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cGrenadeSoundEvent::RetScriptTypeRegistration() const
    {
        return &g_cGrenadeSoundEvent;
    }

    int cGrenadeSoundEvent::vf8()
    {
        return 800;
    }
}

namespace Equip
{
    // CD2 0x82FCFF38: register the class factory.
    static RWS::CClassFactory::CRegistrar cGrenadeRegistrar(
        "cGrenade", cGrenade::MakeNew, 0x9C0, false);

    static GOM::cProtoRegistrar cGrenadeSpawningRegistrar(
        cGrenade::StaticCreateClass(), cGrenade::SpawnFromPrototype);

    RWS::CAttributeHandler *cGrenade::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cGrenadePrototype(packet);
    }

    const char *cGrenade::RetClassName() const
    {
        return "cGrenade";
    }

    RWS::CAttributeHandler *cGrenade::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cGrenade;
        return 0;
    }

    // CD2 script-type registration names this child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cGrenade> cGrenadeScriptRegistrar(
        "cGrenade", "cWeapon");

    Fun_Runtime::cClass &cGrenade::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x3E8A, "cGrenade", 0x9C0);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cGrenade::ms_pcGrenadeClass = &cGrenade::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cGrenadecWeaponInheritRegistrar(
        cGrenade::StaticCreateClass(), cWeapon::StaticCreateClass());

    const Fun_Runtime::cClass &cGrenade::RetClass() const
    {
        return *ms_pcGrenadeClass;
    }

    bool cGrenade::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcGrenadeClass->IsA(c);
    }

    const Fun_Runtime::cScriptTypeRegistration *cGrenade::RetScriptTypeRegistration() const
    {
        return &cGrenadeScriptRegistrar;
    }

    void cGrenade::STATE_Detonating::BeginState(Fun_Runtime::cStateMachine *machine)
    {
        static_cast<cGrenade *>(machine)->BeginDetonation();
    }

    void cGrenade::STATE_Detonating::Process(Fun_Runtime::cStateMachine *machine)
    {
        static_cast<cGrenade *>(machine)->ProcessDetonation();
    }

    void cGrenade::STATE_Detonating::EndState(Fun_Runtime::cStateMachine *machine)
    {
        static_cast<cGrenade *>(machine)->EndDetonation();
    }

    inline Fun_Runtime::State *cGrenade::StaticRetSTATE_Detonating()
    {
        static STATE_Detonating s_State;
        return &s_State;
    }

    Fun_Runtime::State *cGrenade::RetSTATE_Detonating() const
    {
        return StaticRetSTATE_Detonating();
    }

    Fun_Runtime::State *cGrenade::RetSTATE_Detonating()
    {
        return StaticRetSTATE_Detonating();
    }

    cGrenade::~cGrenade()
    {
        if (m_pTrailVFX)
        {
            m_pTrailVFX->StopEmitters();
            m_pTrailVFX->SetAsOrphan();
            m_pTrailVFX->Release();
            m_pTrailVFX = 0;
        }
    }

    void cGrenade::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        cWeapon::HandleAttributes(pPrototype);
        m_nFuseTime_msec = static_cast<cGrenadePrototype *>(m_pPrototype)->RetMaxFuseTime_msec();
    }

    CHARACTER::cCharacter *cGrenade::RetCharacterLauncher()
    {
        return m_pCharacterLauncher;
    }

    void cGrenade::InitiateOrdinalDetonation(unsigned char)
    {
        InitiateDetonation();
    }

    bool cGrenade::PickUpRequested(cGameBase *pOwnerTest)
    {
        if (IsLive() || IsDetonating() || RetSpeed() > 1.0f)
            return false;
        return cEquipment::PickUpRequested(pOwnerTest);
    }

    void cGrenade::TriggerEnterWater(float fWaterLevel)
    {
        cWeapon::TriggerEnterWater(fWaterLevel);
        BeginFuseDelay();
        m_bTrailFadeOut = true;
    }

    void cGrenade::EndDetonation()
    {
        vf416(0);
    }

    void cGrenade::ImpactAudio(float fDeltaVelocity)
    {
        if (m_GrenadePhysicsAudio.IsRegistered())
            m_GrenadePhysicsAudio.PostImpactEvent(fDeltaVelocity);
    }

    void cGrenade::ScrapeAudio(float fRelativeVelocity)
    {
        if (m_GrenadePhysicsAudio.IsRegistered())
            m_GrenadePhysicsAudio.ContinueScrapeNextUpdate(fRelativeVelocity);
    }

    void cGrenade::PickUpAudio()
    {
        if (m_GrenadePhysicsAudio.IsRegistered())
            m_GrenadePhysicsAudio.PostPickedUpEvent();
    }

    void cGrenade::WaterEntryAudio(float fImpulseValue)
    {
        if (m_GrenadePhysicsAudio.IsRegistered())
            m_GrenadePhysicsAudio.PostWaterEntryEvent(fImpulseValue);
    }

    void cGrenade::WaterExitAudio(float fImpulseValue)
    {
        if (m_GrenadePhysicsAudio.IsRegistered())
            m_GrenadePhysicsAudio.PostWaterExitEvent(fImpulseValue);
    }

    void cGrenade::BeginFuseDelay()
    {
        m_bStartTimer = true;
    }

    bool cGrenade::IsTargetInRange(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (cWeapon::IsTargetInRange(pOwner, pTarget, vecPos, vecTargetFocusPoint))
            return cDynamicBody::IsTargetInRange(pOwner, pTarget, vecPos, vecTargetFocusPoint);
        return false;
    }

    bool cGrenade::CanReleaseNetOwnershipOnInitMsg() const
    {
        return !const_cast<cGrenade *>(this)->IsDetonating();
    }

    Fun_Runtime::RetVal cGrenade::cGrenadePrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}

namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<Equip::cGrenade>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("IsLive", &Equip::cGrenade::IsLive));
        m_lMethods.push_back(CreateScriptMethod("HasExploded", &Equip::cGrenade::HasDetonated));
        m_lMethods.push_back(CreateConstScriptMethod("RetDamageRadius", &Equip::cGrenade::RetDamageRadius));
    }
}
