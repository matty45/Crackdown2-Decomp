// src/Equip/Weapon/cCWHeavyWeapon.cpp
//
// Class: cCWHeavyWeapon (namespace: Equip). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cCWHeavyWeapon.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Weapon/cCWHeavyWeapon.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Weapon/cCWHeavyWeapon.cpp

// CD2 0x82FD2FA8: class descriptor and placement factory.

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
#include "Equip/cCWHeavyWeapon.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/script_type_registrar.h"
#include "rws/classfactory.h"
#include "rw/rwmem.h"
#include <string.h>
#include "ExplosionManager/cExplosionManager.h"
#include "ExplosionManager/cExplosionLevelInfo.h"

// CD2 calls the shared wide-string assign at 0x82438418 with offset/count arguments.
// Keep this external instantiation opaque, as in the audio and ambience profiles.
extern template std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> > &
    std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> >::assign(
        const std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> > &, size_t, size_t);

namespace Equip
{
    // CD2 0x82FD2F58: register the class factory.
    static RWS::CClassFactory::CRegistrar cCWHeavyWeaponRegistrar(
        "cCWHeavyWeapon", cCWHeavyWeapon::MakeNew, 0xA20, false);

    static GOM::cProtoRegistrar cCWHeavyWeaponSpawningRegistrar(
        cCWHeavyWeapon::StaticCreateClass(), cCWHeavyWeapon::SpawnFromPrototype);

    RWS::CAttributeHandler *cCWHeavyWeapon::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cCWHeavyWeaponPrototype(packet);
    }

    const char *cCWHeavyWeapon::RetClassName() const
    {
        return "cCWHeavyWeapon";
    }

    RWS::CAttributeHandler *cCWHeavyWeapon::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cCWHeavyWeapon;
        return 0;
    }

    // CD2 script-type registration names this child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cCWHeavyWeapon> cCWHeavyWeaponScriptRegistrar(
        "cCWHeavyWeapon", "cCWWeapon");

    Fun_Runtime::cClass &cCWHeavyWeapon::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x4269, "cCWHeavyWeapon", 0xA20);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cCWHeavyWeapon::ms_pcCWHeavyWeaponClass = &cCWHeavyWeapon::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cCWHeavyWeaponcCWWeaponInheritRegistrar(
        cCWHeavyWeapon::StaticCreateClass(), cCWWeapon::StaticCreateClass());

    const Fun_Runtime::cClass &cCWHeavyWeapon::RetClass() const
    {
        return *ms_pcCWHeavyWeaponClass;
    }

    bool cCWHeavyWeapon::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCWHeavyWeaponClass->IsA(c);
    }

    // CD2 0x8262FCB0 has no derived cleanup beyond vtable restoration.
    cCWHeavyWeapon::~cCWHeavyWeapon()
    {
    }

    void cCWWeapon::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        cWeapon::HandleAttributes(pPrototype);
    }

    bool cCWHeavyWeapon::IsTargetTooClose(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
        const Fun_Runtime::Vec3 &vecTargetFocusPoint) const
    {
        if (!cCWWeapon::IsTargetTooClose(pOwner, pTarget, vecPos, vecTargetFocusPoint) &&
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

    bool cCWHeavyWeapon::IsTargetAreaClear(CHARACTER::cCharacter *pOwner, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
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

    const Fun_Runtime::cScriptTypeRegistration *cCWHeavyWeapon::RetScriptTypeRegistration() const
    {
        return &cCWHeavyWeaponScriptRegistrar;
    }

    cCWHeavyWeapon::cCWHeavyWeaponPrototype::cCWHeavyWeaponPrototype(const RWS::CAttributePacket &packet)
        : cCWWeaponPrototype(packet), m_fInitProjectileVel(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_fWeaponSoundVolume(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0), m_sProjectileName("")
    {
        m_nExplosiveLevel[0] = 0;
        m_nExplosiveLevel[1] = 0;
        m_nExplosiveLevel[2] = 0;
        m_nExplosiveLevel[3] = 0;
        m_nExplosiveLevel[4] = 0;
    }

    cCWHeavyWeapon::cCWHeavyWeaponPrototype::~cCWHeavyWeaponPrototype()
    {
    }

    void cCWHeavyWeapon::cCWHeavyWeaponPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cCWWeaponPrototype::HandleAttributes(packet);
        for (RWS::CAttributeCommandIterator it(packet, "cCWHeavyWeapon"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_PROJECTILE_VELOCITY:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fInitProjectileVel = mem; }
                break;
            case CMD_PROJ_PROTO_NAME:
                m_sProjectileName = it->GetAs_char_ptr();
                break;
            case CMD_WeaponSoundVolume:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fWeaponSoundVolume = mem; }
                break;
            case CMD_Explosive_Level1:
                m_nExplosiveLevel[0] = it->GetAs_UInt8();
                break;
            case CMD_Explosive_Level2:
                m_nExplosiveLevel[1] = it->GetAs_UInt8();
                break;
            case CMD_Explosive_Level3:
                m_nExplosiveLevel[2] = it->GetAs_UInt8();
                break;
            case CMD_Explosive_Level4:
                m_nExplosiveLevel[3] = it->GetAs_UInt8();
                break;
            case CMD_Explosive_Level5:
                m_nExplosiveLevel[4] = it->GetAs_UInt8();
                break;
            }
        }
        if (strcmp(m_pName, "MP_WEPGEN07_RLauncher") == 0)
            m_nPvPKillPoints = 15;
    }

    Fun_Runtime::RetVal cCWHeavyWeapon::cCWHeavyWeaponPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
