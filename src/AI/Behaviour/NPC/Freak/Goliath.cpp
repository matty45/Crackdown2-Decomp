// src/AI/Behaviour/NPC/Freak/Goliath.cpp
//
// Class: Goliath (namespace: AI). Set up automatically: no function is matched yet. The address range and the evidence
// for it are in config/splits.txt; RuffKing's object for it is Goliath.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/AI/Behaviour/NPC/Freak/Goliath.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/AI/Behaviour/NPC/Freak/Goliath.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cAIEventManager.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cChaseBehaviour.h"
#include "rws/classfactory.h"
#include "AI/Goliath.h"
#include "AI/cGoliathPatrolRouteEvent.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include <float.h>

namespace AI
{
    RWS::CAttributeHandler *Goliath::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new GoliathPrototype(packet);
    }

    const char *Goliath::RetClassName() const
    {
        return "Goliath";
    }

    // CD2 0x824B0F28: placement factory; NPCBehaviourSM's constructor stays out of line, the rest is inlined.
    RWS::CAttributeHandler *Goliath::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) Goliath;
        return 0;
    }

    Fun_Runtime::cClass &Goliath::StaticCreateClass()
    {
        static Fun_Runtime::cClass *GoliathClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "Goliath", 0x100);
        return *GoliathClass;
    }

    const Fun_Runtime::cClass *Goliath::ms_pGoliathClass = &Goliath::StaticCreateClass();

    const Fun_Runtime::cClass &Goliath::RetClass() const
    {
        return *ms_pGoliathClass;
    }

    bool Goliath::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pGoliathClass->IsA(c);
    }

    bool Goliath::HasControlsVelocityOverride() const
    {
        return !m_vVelocityOverride.IsEqual(Fun_Runtime::ZeroVec, FLT_EPSILON);
    }

    void Goliath::SetControlsVelocityOverride(const Fun_Runtime::Vec3 &vel)
    {
        m_vVelocityOverride = vel;
    }

    unsigned char Goliath::GetStateReplicationInfo() const
    {
        unsigned char nInfo = 0;
        if (m_nState == 0x05)
            return 0x80;
        if (m_nUnknownE4 != 0xFFFF)
            nInfo = (unsigned char)(m_nUnknownE4 & 0x7F);
        return nInfo;
    }

    unsigned int Goliath::RetCorpseFadeOutTimeMillis() const
    {
        return 3500;
    }

    void Goliath::OnExit()
    {
        if (m_pOnTookDamageSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pOnTookDamageSub);
            m_pOnTookDamageSub = 0;
        }
        if (m_pOnDiedSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pOnDiedSub);
            m_pOnDiedSub = 0;
        }
    }

    void Goliath::STATE_Enter_PostSpawn()
    {
        // 500001 is Burn's nANIM_ScroungerEmerge.
        m_pHost->ActivateFullBodyAnimateAgent(500001, 0x14);
    }

    void Goliath::STATE_Enter_Flinch()
    {
        // 115001 is Burn's animation id for the flinch.
        m_pHost->ActivateFullBodyAnimateAgent(115001, 0x14);
    }

    void Goliath::STATE_Enter_AnimFromEvent()
    {
        if (m_pLastEvent)
            m_pHost->ActivateFullBodyAnimateAgent(m_pLastEvent->m_nAnimID, 0x14);
        else
            ChangeState(2);
    }

    void Goliath::OnEnterReplicatedState(unsigned char nReplicatedState)
    {
        InitBehaviour();
        if (nReplicatedState & 0x80)
        {
            m_nUnknownE4 = 0xFFFF;
            ChangeState(5);
        }
        else
        {
            m_nUnknownE4 = nReplicatedState & 0x7F;
            ChangeState(2);
        }
    }

    void Goliath::OnCharacterEvent(unsigned char, unsigned char nEventSubType, unsigned char nEvent)
    {
        if (m_nState == 7)
            return;
        if (nEventSubType == 2)
        {
            if (nEvent != 3)
                return;
            if (m_nState == 6)
            {
                OnRouteEventComplete();
                return;
            }
            if (m_nState == 1)
            {
                ChangeState(2);
                return;
            }
            OnRouteEventComplete();
            return;
        }
        if (nEventSubType == 0x0D && (nEvent == 3 || nEvent == 2 || nEvent == 4))
            OnRouteEventComplete();
    }

    void Goliath::OnRouteEventComplete()
    {
        if (m_pLastEvent && ++m_nNumEventRepetitions < m_pLastEvent->RetNumRepetitions())
        {
            TriggerPatrolRouteEvent(false);
        }
        else if (m_pLastEvent &&
                 (m_pLastEvent = static_cast<cGoliathPatrolRouteEvent *>(m_pLastEvent->RetNextEvent())) != 0)
        {
            TriggerPatrolRouteEvent(true);
        }
        else
        {
            ChangeState(2);
        }
    }

    static RWS::CClassFactory::CRegistrar GoliathRegistrar(
        "Goliath", Goliath::MakeNew, 0x100, false);

    // CD2 0x82F93AA0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar GoliathNPCBehaviourSMInheritRegistrar(
        AI::Goliath::StaticCreateClass(), AI::NPCBehaviourSM::StaticCreateClass());

    // CD2 0x82F93B58: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar GoliathSpawningRegistrar(
        Goliath::StaticCreateClass(), Goliath::SpawnFromPrototype);
}
