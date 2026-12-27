// src/Equip/Weapon/cExplosiveGrenade.cpp
//
// Class: cExplosiveGrenade (namespace: Equip). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cExplosiveGrenade.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Weapon/cExplosiveGrenade.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Weapon/cExplosiveGrenade.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "Equip/cExplosiveGrenade.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/proto_registrar.h"
#include "cd2/memory.h"
#include "ExplosionManager/cExplosionManager.h"
#include "ExplosionManager/cExplosionLevelInfo.h"
#include <new>
#include "rws/classfactory.h"
#include "AI/cAcidGrenadeExplodeEvent.h"

namespace Equip
{
    RWS::CAttributeHandler *cExplosiveGrenade::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cExplosiveGrenadePrototype(packet);
    }

    const char *cExplosiveGrenade::RetClassName() const
    {
        return "cExplosiveGrenade";
    }

    // CD2 0x82FCFAA8: register the class factory.
    static RWS::CClassFactory::CRegistrar cExplosiveGrenadeRegistrar(
        "cExplosiveGrenade", cExplosiveGrenade::MakeNew, 0x9D0, false);

    static GOM::cProtoRegistrar cExplosiveGrenadeSpawningRegistrar(
        cExplosiveGrenade::StaticCreateClass(), cExplosiveGrenade::SpawnFromPrototype);

    // CD2 script-type registration names this child and parent.
    Fun_Runtime::cScriptTypeRegistrar<cExplosiveGrenade> cExplosiveGrenadeScriptRegistrar(
        "cExplosiveGrenade", "cGrenade");

    RWS::CAttributeHandler *cExplosiveGrenade::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cExplosiveGrenade;
        return 0;
    }

}

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cAcidGrenadeExplodeEvent::RetScriptTypeRegistration() const
    {
        return &g_cAcidGrenadeExplodeEvent;
    }
}

namespace Equip
{
    Fun_Runtime::cClass &cExplosiveGrenade::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x3E8B, "cExplosiveGrenade", 0x9D0);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cExplosiveGrenade::ms_pcExplosiveGrenadeClass = &cExplosiveGrenade::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cExplosiveGrenadecGrenadeInheritRegistrar(
        cExplosiveGrenade::StaticCreateClass(), cGrenade::StaticCreateClass());

    bool cExplosiveGrenade::IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (!cGrenade::IsTargetTooClose(pOwner, pTarget, vecPos, vecTargetFocusPoint) &&
            ExplosionManager::cExplosionManager::RetExplosionManager())
        {
            unsigned char nLevel = RetExplosiveLevelForOwner(pOwner);
            ExplosionManager::cExplosionLevelInfo *pInfo =
                ExplosionManager::cExplosionManager::RetExplosionManager()->RetLevelInfo(nLevel);
            if (pInfo)
                return pInfo->IsTargetTooClose(pOwner, pTarget, vecPos, vecTargetFocusPoint);
        }
        return false;
    }

    const Fun_Runtime::cClass &cExplosiveGrenade::RetClass() const
    {
        return *ms_pcExplosiveGrenadeClass;
    }

    bool cExplosiveGrenade::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcExplosiveGrenadeClass->IsA(c);
    }

    cExplosiveGrenade::~cExplosiveGrenade()
    {
    }

    void cExplosiveGrenade::InitiateOrdinalDetonation(unsigned char nOrdinal)
    {
        m_nOrdinal = nOrdinal;
        InitiateDetonation();
    }

    void cExplosiveGrenade::Launched(cGameBase *pAttacker)
    {
        cGrenade::Launched(pAttacker);
        SetExplosiveLevel(RetExplosiveLevelForOwner(pAttacker));
    }

    void cExplosiveGrenade::SetExplosiveLevel(unsigned int nLevel)
    {
        if (m_pExplosive)
            m_pExplosive->SetLevel(nLevel);
    }

    bool cExplosiveGrenade::IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (ExplosionManager::cExplosionManager::RetExplosionManager())
        {
            unsigned char nLevel = RetExplosiveLevelForOwner(pOwner);
            ExplosionManager::cExplosionLevelInfo *pInfo =
                ExplosionManager::cExplosionManager::RetExplosionManager()->RetLevelInfo(nLevel);
            if (pInfo)
                return pInfo->IsTargetAreaClear(pOwner, pTarget, vecTargetFocusPoint);
        }
        return true;
    }

    float cExplosiveGrenade::RetDamageRadius() const
    {
        unsigned char nLevel = RetExplosiveLevel();
        ExplosionManager::cExplosionLevelInfo *pInfo =
            ExplosionManager::cExplosionManager::RetExplosionManager()->RetLevelInfo(nLevel);
        if (pInfo)
            return pInfo->RetDamageRadius();
        return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
    }

    unsigned char cExplosiveGrenade::RetExplosiveLevelForOwner(const cNonGameBase *pOwner) const
    {
        unsigned char nSkillLevel = RetExplosivesSkillLevel(pOwner);
        return static_cast<cExplosiveGrenadePrototype *>(m_pPrototype)->RetExplosiveLevel(nSkillLevel);
    }

    Fun_Runtime::RetVal cExplosiveGrenade::cExplosiveGrenadePrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
