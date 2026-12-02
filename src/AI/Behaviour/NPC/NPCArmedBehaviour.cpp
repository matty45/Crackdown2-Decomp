// AI/Behaviour/NPC/NPCArmedBehaviour.cpp: RuffKing's Libraries/Shared/AI/Behaviour/NPC/NPCArmedBehaviour.cpp.
// Its text range and the evidence for it are in config/splits.txt.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/NPCBehaviour.h"
#include "AI/NPCArmedBehaviour.h"
#include "AI/BehaviourClassID.h"
#include "cd2/memory.h"
#include "AI/cAiPlayer.h"

namespace AI
{
    // CD2 0x824A7DF0 / 0x824A7E00: slots 0 and 1 of NPCArmedBehaviour's registered-class table (0x82108BD8, which its
    // constructor 0x824A8070 installs); they read the descriptor pointer that 0x82F91630 sets from 0x824A7E80.
    const Fun_Runtime::cClass &NPCArmedBehaviour::RetClass() const
    {
        return *ms_pNPCArmedBehaviourClass;
    }

    bool NPCArmedBehaviour::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pNPCArmedBehaviourClass->IsA(c);
    }

    unsigned char NPCArmedBehaviour::GetStateReplicationInfo() const
    {
        return static_cast<unsigned char>(m_nMainState);
    }

    void NPCArmedBehaviour::OnEnterReplicatedState(unsigned char state)
    {
        OnReplicatedEnter(state);
    }

    Fun_Runtime::cClass &NPCArmedBehaviour::StaticCreateClass()
    {
        static Fun_Runtime::cClass *NPCArmedBehaviourClass =
            new Fun_Runtime::cClass(g_nBehaviourClassID++, "NPCArmedBehaviour", 0xF0);
        return *NPCArmedBehaviourClass;
    }

    const Fun_Runtime::cClass *NPCArmedBehaviour::ms_pNPCArmedBehaviourClass = &NPCArmedBehaviour::StaticCreateClass();

    // CD2 0x82F91658: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar NPCArmedBehaviourNPCBehaviourInheritRegistrar(
        AI::NPCArmedBehaviour::StaticCreateClass(), AI::NPCBehaviour::StaticCreateClass());

    void NPCArmedBehaviour::SetTargetAndEnemy(CHARACTER::cCharacter *pCharacter, const Fun_Runtime::Vec3 &vPos)
    {
        SetTargetAndEnemy(pCharacter, vPos, 0x400E);
    }

    void NPCArmedBehaviour::SetTargetAndEnemy(CHARACTER::cCharacter *pCharacter, const Fun_Runtime::Vec3 &vPos,
                                              unsigned int nTargetFlags)
    {
        m_pHost->m_TargetCache.SetTarget(pCharacter, vPos, nTargetFlags);
        m_pHost->SetEnemy(pCharacter, 3);
    }

    NPCArmedBehaviour::NPCArmedBehaviour()
        : m_nMainState(eMAIN_Null), m_nSubState(0), m_bIsAmbient(false), m_nAmbientAnimID(0)
    {
    }

    void NPCArmedBehaviour::SetReactResupplyPoint(const Fun_Runtime::Vec3 &position, const Fun_Runtime::Vec3 &heading)
    {
        m_vReactResupply = position;
        m_vRespawnHeading = heading;
        m_bReactResupplyPointSet = true;
        ChangeMainState(eMAIN_ReactResupply);
    }

    void NPCArmedBehaviour::OnReplicatedEnter(unsigned char state)
    {
        OnEnter();
        ChangeMainState(static_cast<eState>(state));
    }

    void NPCArmedBehaviour::OnDied(CHARACTER::cCharacter *, cAIEvent *)
    {
        ChangeMainState(eMAIN_Null);
        m_pHost->RetCharacterBrain()->ClearActiveAgent();
    }

    void NPCArmedBehaviour::Update(float)
    {
        switch (m_nMainState)
        {
        case eMAIN_Idle:
            OnIdle();
            break;
        case eMAIN_Investigate:
            OnInvestigating();
            break;
        case eMAIN_Patrol:
            OnPatrolling();
            break;
        case eMAIN_Attack:
            OnAttacking();
            break;
        case eMAIN_Cover:
            OnCover();
            break;
        case eMAIN_Retreat:
            OnRetreating();
            break;
        case eMAIN_ReactResupply:
            OnReactResupply();
            break;
        case eMAIN_Ambient:
            OnAmbient();
            break;
        case eMAIN_Drive:
            OnDrive();
            break;
        }
    }

    void NPCArmedBehaviour::ChangeMainState(eState state)
    {
        m_nMainState = state;
    }

    void NPCArmedBehaviour::ChangeSubState(unsigned int state)
    {
        ExitSubState();
        EnterSubState(state);
    }

    void NPCArmedBehaviour::EnterSubState(unsigned int state)
    {
        m_nSubState = state;
        switch (m_nMainState)
        {
        case eMAIN_Idle:
            EnterSubStateIdle();
            break;
        case eMAIN_Investigate:
            EnterSubStateInvestigating();
            break;
        case eMAIN_Patrol:
            EnterSubStatePatrolling();
            break;
        case eMAIN_Attack:
            EnterSubStateAttacking();
            break;
        case eMAIN_Cover:
            EnterSubStateCover();
            break;
        case eMAIN_Retreat:
            EnterSubStateRetreating();
            break;
        case eMAIN_ReactResupply:
            EnterSubStateReactResupply();
            break;
        case eMAIN_Ambient:
            EnterSubStateAmbient();
            break;
        case eMAIN_Drive:
            EnterSubStateDrive();
            break;
        }
    }

    void NPCArmedBehaviour::ExitSubState()
    {
        switch (m_nMainState)
        {
        case eMAIN_Idle:
            ExitSubStateIdle();
            break;
        case eMAIN_Investigate:
            ExitSubStateInvestigating();
            break;
        case eMAIN_Patrol:
            ExitSubStatePatrolling();
            break;
        case eMAIN_Attack:
            ExitSubStateAttacking();
            break;
        case eMAIN_Cover:
            ExitSubStateCover();
            break;
        case eMAIN_Retreat:
            ExitSubStateRetreating();
            break;
        case eMAIN_ReactResupply:
            ExitSubStateReactResupply();
            break;
        case eMAIN_Ambient:
            ExitSubStateAmbient();
            break;
        case eMAIN_Drive:
            ExitSubStateDrive();
            break;
        }
    }
}
