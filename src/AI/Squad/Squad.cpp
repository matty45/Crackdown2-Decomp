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
#include "gom/non_game_base.h"
#include "network/SNetGlobalData.h"
#include "AI/Squad.h"
#include "AI/SquadPrototype.h"
#include "AI/cSquadTargetEvent.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "Vehicle/cVehicle.h"
#include "CHARACTER/cCharacter.h"
#include "AI/cAiPlayer.h"
#include "Activity/cSquadSpawnPoint.h"
#include "Activity/cActivityManager.h"
#include "fun_runtime/maths.h"

namespace AI
{
    RWS::CAttributeHandler *Squad::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new SquadPrototype(packet);
    }

    const char *Squad::RetClassName() const
    {
        return "Squad";
    }

    static RWS::CClassFactory::CRegistrar SquadRegistrar(
        "Squad", Squad::MakeNew, 0x390, false);

    const Fun_Runtime::cScriptTypeRegistration *cSquadTargetEvent::RetScriptTypeRegistration() const
    {
        return &g_cSquadTargetEvent;
    }

    Fun_Runtime::cClass &Squad::StaticCreateClass()
    {
        static Fun_Runtime::cClass *SquadClass = new Fun_Runtime::cClass(0x6A597, "Squad", 0x390);
        return *SquadClass;
    }

    const Fun_Runtime::cClass *Squad::ms_pSquadClass = &Squad::StaticCreateClass();

    const Fun_Runtime::cClass &Squad::RetClass() const
    {
        return *ms_pSquadClass;
    }

    bool Squad::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pSquadClass->IsA(c);
    }

    void Squad::MakeSimulatedProxy()
    {
        if (m_eNetRole == eNR_SimulatedProxy || m_bIsTransitioning)
            return;
        RetUniqueID();
        m_nNodeID = 0xFF;
        SetNetRole(eNR_SimulatedProxy);
        unsigned int nTime = gNetGlobalDataVar.m_bHasValidSharedTime
            ? gNetGlobalDataVar.m_nSharedTimeOffset + gNetGlobalDataVar.m_nLocalTime
            : 0;
        SetOwnerShipTimeStamp(nTime);
        if (m_bRegisteredWithReplicationManager)
            Network::cReplicationManager::UnRegisterReplicatedClass(this);
    }

    bool Squad::IsOwnedLocally()
    {
        return IsAuthority();
    }

    void Squad::UpdateSquadStatus(unsigned int nMapStatus)
    {
        m_nSpawnMapStatus = nMapStatus;
        if (!m_vMembers.empty())
        {
            for (cNonGameBase **ppMember = m_vMembers.begin(); ppMember != m_vMembers.end(); ++ppMember)
            {
                cNonGameBase *pMember = *ppMember;
                if (pMember && pMember->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
                {
                    CHARACTER::cCharacter *pCharacter = static_cast<CHARACTER::cCharacter *>(pMember);
                    if (pCharacter->RetAiPlayer())
                        pCharacter->RetAiPlayer()->m_nMapStatus = static_cast<AI::cAiPlayer::etMapStatus>(nMapStatus);
                }
            }
        }
    }

    // RuffKing's free function; CD2 0x824DA540 looks the squad up in its registry (word 8 of the shared
    // per-type table) and reports the transition flag of an authority squad.
    bool IsATransitioningSquad(unsigned int nID)
    {
        Squad *pSquad = 0;
        if (nID && Vehicle::g_83801580[8])
            pSquad = static_cast<Squad *>(Vehicle::Ext_82821108(Vehicle::g_83801580[8], nID));
        if (pSquad && pSquad->IsAuthority())
            return pSquad->IsTransitioning();
        return false;
    }

    void Squad::SetPingedFieldStatesForNode(unsigned char nNodeID)
    {
        SetFieldStateForNode(nNodeID, sReplicatedField::WriteAlwaysOnce, 1);
    }

    // RuffKing's (Squad.cpp, out of line there, where it also asserts the count against SlowCountSetBits); CD2 has no
    // copy and expands it into its callers.
    inline unsigned char CountSetBits(unsigned int nBitfield)
    {
        int nCount = 0;
        for (unsigned int nBits = nBitfield; nBits != 0; nBits &= nBits - 1)
            ++nCount;
        return (unsigned char)nCount;
    }

    inline Activity::cSquadSpawnPoint &Squad::RetSquadSpawner()
    {
        return *static_cast<Activity::cSquadSpawnPoint *>(m_pSpawner);
    }

    unsigned char Squad::RetFreeAISlotCount()
    {
        unsigned char nFreeSlots = 0;
        if (!m_bIsDeletingMembers)
        {
            unsigned char nFreeSpawns = CountSetBits(m_nAISpawnMask & ~m_nDeathFlags);
            unsigned char nMaxRespawns = RetSquadSpawner().RetMaxRespawn();
            unsigned char nRespawns = CountSetBits(m_nAIRespawnMask);
            if (nRespawns <= nMaxRespawns)
                nMaxRespawns = nRespawns;
            unsigned char nUsedRespawns = CountSetBits(m_nAIRespawnMask & m_nDeathFlags);
            nFreeSlots = nFreeSpawns + Fun_Runtime::Max<int>(nMaxRespawns - nUsedRespawns, 0);
        }
        return nFreeSlots;
    }

    // WIP: only CD2 0x824D9AB0's opening guard and first flag store are reconstructed. The rest (registry
    // notification, spawner/member flags, replication teardown, spawner clear) is still open.
    void Squad::PrepareSquadForDelete()
    {
        if (m_bIsDeletingSquad)
            return;
        m_bIsDeletingMembers = true;
    }

    void Squad::ForceDelete()
    {
        RetUniqueID();
        if (!m_bIsDeletingSquad)
        {
            PrepareSquadForDelete();
            Activity::cActivityManager::RetActivityManager().RequestDelete(this);
        }
    }

    // CD2 0x82F9D298: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar SquadcNonGameBaseInheritRegistrar(
        AI::Squad::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x82F9D350: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar SquadSpawningRegistrar(
        Squad::StaticCreateClass(), Squad::SpawnFromPrototype);

    RWS::CAttributeHandler *Squad::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) Squad;
        return 0;
    }
}
