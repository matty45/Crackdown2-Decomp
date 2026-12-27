// src/Equip/Weapon/cHarpoonBolt.cpp
//
// Class: cHarpoonBolt (namespace: Equip). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cHarpoonBolt.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/Weapon/cHarpoonBolt.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/Weapon/cHarpoonBolt.cpp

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
#include "Equip/cWeaponProjectile.h"
#include "rws/classfactory.h"
#include "Equip/cHarpoonBolt.h"
#include "cd2/memory.h"
#include <new>

namespace Equip
{
    const Fun_Runtime::cClass &cHarpoonBolt::RetClass() const
    {
        return *ms_pcHarpoonBoltClass;
    }

    bool cHarpoonBolt::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHarpoonBoltClass->IsA(c);
    }

    RWS::CAttributeHandler *cHarpoonBolt::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHarpoonBoltPrototype(packet);
    }

    const char *cHarpoonBolt::RetClassName() const
    {
        return "cHarpoonBolt";
    }

    Fun_Runtime::cClass &cHarpoonBolt::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cHarpoonBoltClass = new Fun_Runtime::cClass(0x42CB, "cHarpoonBolt", 0x910);
        return *cHarpoonBoltClass;
    }

    const Fun_Runtime::cClass *cHarpoonBolt::ms_pcHarpoonBoltClass = &cHarpoonBolt::StaticCreateClass();

    RWS::CAttributeHandler *cHarpoonBolt::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cHarpoonBolt;
        return 0;
    }

    void cHarpoonBolt::SetDeletingReason(char reason)
    {
        m_eDeleteReason = reason;
    }

    char cHarpoonBolt::GetDeletingReason()
    {
        return m_eDeleteReason;
    }

    cGameBase *cHarpoonBolt::RetAttachedObject()
    {
        return m_pAttatchedObject;
    }

    CHARACTER::cCharacter *cHarpoonBolt::RetAttachedCharacter()
    {
        return m_pHarpoonedCharacter;
    }

    cHarpoonBolt::~cHarpoonBolt()
    {
    }

    void cHarpoonBolt::Slot64()
    {
        PHYSICS::cNetDynamicBody::Slot64();
    }

    // CD2 0x82628228: each of the three conditions ends the request on its own (the compiler merges the three blocks at the
    // first one's place). RuffKing's build tests them together.
    bool cHarpoonBolt::CheckForReplicationActivation()
    {
        if (!m_bFlagForOwnershipChange)
            return false;
        if (m_eNetRole == eNR_Authority)
        {
            m_bFlagForOwnershipChange = false;
            return false;
        }
        if (!m_bFixUpProcessed)
        {
            m_bFlagForOwnershipChange = false;
            return false;
        }
        if (m_CharacterID == -1 && m_BodyID == -1)
        {
            m_bFlagForOwnershipChange = false;
            return false;
        }
        return true;
    }

    static RWS::CClassFactory::CRegistrar cHarpoonBoltRegistrar(
        "cHarpoonBolt", cHarpoonBolt::MakeNew, 0x910, false);

    // CD2 0x82FD1E30: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cHarpoonBoltcWeaponProjectileInheritRegistrar(
        Equip::cHarpoonBolt::StaticCreateClass(), Equip::cWeaponProjectile::StaticCreateClass());

    // CD2 0x82FD1EE8: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cHarpoonBoltSpawningRegistrar(
        cHarpoonBolt::StaticCreateClass(), cHarpoonBolt::SpawnFromPrototype);

    void cHarpoonBolt::cHarpoonBoltPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cWeaponProjectilePrototype::HandleAttributes(packet);
    }

    Fun_Runtime::RetVal cHarpoonBolt::cHarpoonBoltPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
