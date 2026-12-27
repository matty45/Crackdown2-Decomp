// src/Equip/Weapon/cHWProjectile.cpp
//
// Class: cHWProjectile (namespace: Equip). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cHWProjectile.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Weapon/cHWProjectile.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Weapon/cHWProjectile.cpp

// CD2 0x82FD26F8: runtime class inheritance registration.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "cd2/memory.h"
#include "ExplosionManager/cExplosionManager.h"
#include "ExplosionManager/cExplosionLevelInfo.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Equip/cFlocket.h"
#include "Equip/cWeaponProjectile.h"
#include "rws/classfactory.h"
#include "UI/Map.h"

namespace Equip
{
    const Fun_Runtime::cClass &cHWProjectile::RetClass() const
    {
        return *ms_pcHWProjectileClass;
    }

    bool cHWProjectile::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHWProjectileClass->IsA(c);
    }

    RWS::CAttributeHandler *cHWProjectile::MakeNew(const RWS::CAttributePacket &attr, bool)
    {
        return new cHWProjectilePrototype(attr);
    }

    Fun_Runtime::cClass &cHWProjectile::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cHWProjectileClass = new Fun_Runtime::cClass(17002, "cHWProjectile", 0x970);
        return *cHWProjectileClass;
    }

    const Fun_Runtime::cClass *cHWProjectile::ms_pcHWProjectileClass = &cHWProjectile::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cHWProjectilecWeaponProjectileInheritRegistrar(
        Equip::cHWProjectile::StaticCreateClass(), Equip::cWeaponProjectile::StaticCreateClass());

    // CD2 0x82FD2760: register the class factory.
    static RWS::CClassFactory::CRegistrar cHWProjectileRegistrar(
        "cHWProjectile", cHWProjectile::MakeNew, 0x970, false);

    // CD2 0x82FD27B0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cHWProjectileSpawningRegistrar(
        cHWProjectile::StaticCreateClass(), cHWProjectile::SpawnFromPrototype);

    const char *cHWProjectile::RetClassName() const
    {
        return "cHWProjectile";
    }

    RWS::CAttributeHandler *cHWProjectile::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cHWProjectile;
        return 0;
    }

    // CD2 0x8262AAF8. Not claimed: its copy expands the audio object's destructor, which is not modelled
    // (Audio/cProjectileGameObject.h); defining it emits the class's table, deleting destructor and adjustor thunks.
    cHWProjectile::~cHWProjectile()
    {
        ReleaseEffect();
    }

    Fun_Runtime::RetVal cHWProjectile::Init(GOM::cObjectPrototype *pPrototype)
    {
        Fun_Runtime::RetVal result = cEquipment::Init(pPrototype);
        m_nGameImportance = eGI_Critical;
        ExplosionManager::cExplosionManager::RetExplosionManager()->GetExplosive(&m_pExplosive);
        if (m_pExplosive)
            m_pExplosive->Init(this, 1, false, this, true);
        return result;
    }

    Fun_Runtime::RetVal cHWProjectile::Term()
    {
        UI::Map::RemoveMarker(UI::Map::eMarkerType_HWProjectile, this);
        ReleaseEffect();
        ExplosionManager::cExplosionManager::RetExplosionManager()->ReturnExplosive(&m_pExplosive);
        cEquipment::LeavePhysicalState();
        if (!m_bMultiplayerPickup)
        {
            cGameBase::LeaveRenderableState();
            ReleaseAttachedVFX(false);
        }
        return cEquipment::Term();
    }

    void cHWProjectile::SetStatus(Equip::cEquipment::EQUIP_STATUS eStatus)
    {
        cWeaponProjectile::SetStatus(eStatus);
        m_nGameImportance = eGI_Critical;
    }

    void cHWProjectile::NotifyDetonation(cGameBase *, CHARACTER::cCharacterInterface *, unsigned char)
    {
        m_nGameImportance = eGI_Default;
    }

    void cHWProjectile::SetExplosiveSkillLevel(unsigned char nLevel)
    {
        if (m_pExplosive)
            m_pExplosive->SetLevel(nLevel);
    }

    void cHWProjectile::ReleaseEffect()
    {
        if (m_pEffectInstance)
        {
            m_pEffectInstance->StopEmitters();
            m_pEffectInstance->SetAsOrphan();
            m_pEffectInstance->Release();
            m_pEffectInstance = 0;
        }
    }

    bool cHWProjectile::IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (m_pExplosive)
            return m_pExplosive->IsTargetTooClose(pOwner, pTarget, vecPos, vecTargetFocusPoint);
        return false;
    }

    bool cHWProjectile::IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (m_pExplosive)
            return m_pExplosive->IsTargetAreaClear(pOwner, pTarget, vecTargetFocusPoint);
        return true;
    }

    float cHWProjectile::RetDamageRadius() const
    {
        if (m_pExplosive)
        {
            unsigned char nLevel = m_pExplosive->RetLevel();
            ExplosionManager::cExplosionLevelInfo *pInfo =
                ExplosionManager::cExplosionManager::RetExplosionManager()->RetLevelInfo(nLevel);
            if (pInfo)
                return pInfo->RetDamageRadius();
        }
        return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
    }

    Fun_Runtime::RetVal cHWProjectilePrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
