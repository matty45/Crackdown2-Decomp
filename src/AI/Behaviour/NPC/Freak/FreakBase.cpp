// src/AI/Behaviour/NPC/Freak/FreakBase.cpp
//
// Class: FreakBase (namespace: AI). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is FreakBase.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/AI/Behaviour/NPC/Freak/FreakBase.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/AI/Behaviour/NPC/Freak/FreakBase.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cChaseBehaviour.h"
#include "AI/cCircleAgent.h"
#include "AI/cCharacterBrain.h"
#include "AI/cReactionAgent.h"
#include "rws/classfactory.h"
#include "rws/time.h"
#include "AI/FreakBase.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include "AI/Squad.h"
#include "AI/cTrainingMission.h"
#include "Activity/cSquadSpawnPoint.h"
#include "AI/cAiTargetInfo.h"
#include "AI/cAIEventManager.h"
#include "AI/cReachedDestinationEvent.h"
#include "AI/cFinishedReactionEvent.h"
#include "AI/cBasePatrolRouteEvent.h"
#include "CHARACTER/controllerevents.h"
#include "Trigger/cTriggerManager.h"
#include "Kaim/CTimeManager.h"
#include <new>

namespace AI
{
    // RuffKing's: the facing (dot product) from which a freak turning to its target starts chasing.
    static const float fSTART_CHASING_DP = 0.866f;

    // CD2 0x823F0830 (outside the scaffolded range): the nearest player within a range and height delta, scanning
    // PLAYER::cPlayer::ms_pcPlayerClass's list.
    CHARACTER::cCharacterInterface *Ext_823F0830(cAiPlayer *pHost, float fMaxRange, float fMaxHeightDelta, bool bFlag);
    // CD2 0x82254AB8 (outside the scaffolded range): re-evaluates a target info's flags after it is cached.
    void Ext_82254AB8(cAiTargetInfo *pTargetInfo);

    RWS::CAttributeHandler *FreakBase::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new FreakPrototype(packet);
    }

    const char *FreakBase::RetClassName() const
    {
        return "FreakBase";
    }

    Fun_Runtime::cClass &FreakBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *FreakBaseClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "FreakBase", 0x120);
        return *FreakBaseClass;
    }

    const Fun_Runtime::cClass *FreakBase::ms_pFreakBaseClass = &FreakBase::StaticCreateClass();

    const Fun_Runtime::cClass &FreakBase::RetClass() const
    {
        return *ms_pFreakBaseClass;
    }

    bool FreakBase::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pFreakBaseClass->IsA(c);
    }

    RWS::CAttributeHandler *FreakBase::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) FreakBase;
        return 0;
    }

    void FreakBase::OnExit()
    {
        if (m_pOnTookDamageSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pOnTookDamageSub);
            m_pOnTookDamageSub = 0;
        }
        if (m_pDestinationReachedSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pDestinationReachedSub);
            m_pDestinationReachedSub = 0;
        }
        if (m_pReactionFinishedSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pReactionFinishedSub);
            m_pReactionFinishedSub = 0;
        }
        if (m_pAcidSackHandle)
        {
            CHARACTER::cCharacter *pCharacter = m_pHost->RetCharacter();
            if (pCharacter)
                pCharacter->TerminateEffect(&m_pAcidSackHandle);
        }
    }

    IBehaviourState *FreakBase::GetState(unsigned char stateIdx)
    {
        // CD2 0x824AC4B0: one state per eFreakBaseState; the Reaction state (14) has no callbacks, and the RushAttack
        // state takes the Attacking state's animation callback.
        static FreakState s_States[eState_FreakStateTotal] =
        {
            FreakState(0, 0, 0, 0, 0, 0, 0),
            FreakState(0, &FreakBase::STATE_Update_PostSpawn, &FreakBase::STATE_Exit_PostSpawn, 0, 0, 0, 0),
            FreakState(&FreakBase::STATE_Enter_Emerging, 0, 0, 0, 0, 0, 0),
            FreakState(0, 0, 0, 0, 0, 0, 0),
            FreakState(&FreakBase::STATE_Enter_Alerted, &FreakBase::STATE_Update_Alerted, &FreakBase::STATE_Exit_Alerted, &FreakBase::STATE_AnimEvent_Alerted, &FreakBase::STATE_Attacked_Alerted, 0, 0),
            FreakState(&FreakBase::STATE_Enter_Idle, &FreakBase::STATE_Update_Idle, &FreakBase::STATE_Exit_Idle, &FreakBase::STATE_AnimEvent_Idle, &FreakBase::STATE_Attacked_Idle, 0, eFlags_CanChangeTarget | eFlags_CanReact),
            FreakState(&FreakBase::STATE_Enter_Ambient, &FreakBase::STATE_Update_Ambient, &FreakBase::STATE_Exit_Ambient, &FreakBase::STATE_AnimEvent_Ambient, &FreakBase::STATE_Attacked_Ambient, 0, eFlags_CanChangeTarget),
            FreakState(&FreakBase::STATE_Enter_Chasing, &FreakBase::STATE_Update_Chasing, &FreakBase::STATE_Exit_Chasing, &FreakBase::STATE_AnimEvent_Chasing, &FreakBase::STATE_Attacked_Chasing, &FreakBase::STATE_ReachedDestination_Chasing, eFlags_CanChangeTarget | eFlags_CanReact),
            FreakState(&FreakBase::STATE_Enter_Circling, &FreakBase::STATE_Update_Circling, 0, 0, 0, 0, eFlags_CanChangeTarget | eFlags_CanReact),
            FreakState(&FreakBase::STATE_Enter_Attacking, &FreakBase::STATE_Update_Attacking, &FreakBase::STATE_Exit_Attacking, &FreakBase::STATE_AnimEvent_Attacking, &FreakBase::STATE_Attacked_Attacking, 0, 0),
            FreakState(&FreakBase::STATE_Enter_RushAttack, &FreakBase::STATE_Update_RushAttack, 0, &FreakBase::STATE_AnimEvent_Attacking, 0, 0, 0),
            FreakState(&FreakBase::STATE_Enter_MoveTo, &FreakBase::STATE_Update_MoveTo, &FreakBase::STATE_Exit_MoveTo, &FreakBase::STATE_AnimEvent_MoveTo, &FreakBase::STATE_Attacked_MoveTo, &FreakBase::STATE_ReachedDestination_MoveTo, eFlags_CanChangeTarget),
            FreakState(&FreakBase::STATE_Enter_FacingUp, &FreakBase::STATE_Update_FacingUp, &FreakBase::STATE_Exit_FacingUp, &FreakBase::STATE_AnimEvent_FacingUp, &FreakBase::STATE_Attacked_FacingUp, 0, eFlags_CanChangeTarget | eFlags_CanReact),
            FreakState(&FreakBase::STATE_Enter_Detonate, 0, &FreakBase::STATE_Exit_Detonate, &FreakBase::STATE_AnimEvent_Detonate, 0, 0, 0),
            FreakState(0, 0, 0, 0, 0, 0, 0),
            FreakState(&FreakBase::STATE_Enter_FollowRoute, &FreakBase::STATE_Update_FollowRoute, &FreakBase::STATE_Exit_FollowRoute, 0, 0, &FreakBase::STATE_ReachedDestination_FollowRoute, 0)
        };
        if (stateIdx >= eState_FreakStateTotal)
            return 0;
        return &s_States[stateIdx];
    }

    bool FreakBase::CanBeAttackedByNPC() const
    {
        return !m_bIsCaged;
    }

    void FreakBase::SetSpawnAction(unsigned char nAction)
    {
        m_nSpawnAction = nAction;
    }

    void FreakBase::OnEnter()
    {
        PlayFreakVOA();
        InitBehaviour();
    }

    // CD2 0x824ABF20: play the prototype's VOA, except during training, as trigger event
    // 298..303 (one per eFreak_VOA_Type from eRambler on).
    void FreakBase::PlayFreakVOA() const
    {
        const FreakPrototype *pPrototype = static_cast<const FreakPrototype *>(m_pPrototype);
        if (!pPrototype)
            return;
        if (cTrainingMission::IsInTraining())
            return;
        int nEvent;
        switch (pPrototype->m_VOAType)
        {
        case eRambler:   nEvent = 0x12A; break;
        case eSlinger:   nEvent = 0x12B; break;
        case eVolatile:  nEvent = 0x12C; break;
        case eScrounger: nEvent = 0x12D; break;
        case eCreeper:   nEvent = 0x12E; break;
        case eGoliath:   nEvent = 0x12F; break;
        default: return;
        }
        Trigger::cTriggerManager::Instance().NotifyEvent(static_cast<Trigger::eTriggerEvent>(nEvent));
    }

    void FreakBase::STATE_AnimEvent_RushAttack(unsigned char nType, int nBaseState, short nEventID)
    {
        STATE_AnimEvent_Attacking(nType, nBaseState, nEventID);
    }

    void FreakBase::SetReactResupplyPoint(const Fun_Runtime::Vec3 &vMoveTo, const Fun_Runtime::Vec3 &vHeading)
    {
        m_vReactResupply = vMoveTo;
        m_vRespawnHeading = vHeading;
        m_bReactResupplyPointSet = true;
        ChangeState(eState_MoveTo);
    }

    void FreakBase::OnCharacterEvent(unsigned char eEventType, unsigned char eEventSubType, unsigned char eEvent)
    {
        if (eEventSubType == CHARACTER::eCEST_FullBodyPlayback)
        {
            switch (eEvent)
            {
            case CHARACTER::eCE_Failed:
            case CHARACTER::eCE_Finished:
            case CHARACTER::eCE_Interupted:
                OnFullBodyAnimFinished();
                break;
            }
        }
        else if (eEventType == CHARACTER::eCET_Stand && eEventSubType == CHARACTER::eCEST_180
                 && eEvent == CHARACTER::eCE_Finished)
            On180TurnFinished();
    }

    void FreakBase::OnFullBodyAnimFinished()
    {
        if (m_nState == eState_Detonate)
            ChangeState(eState_Null);
    }

    void FreakBase::On180TurnFinished()
    {
        if (m_nState == eState_FacingUp && m_nStateToEnterOnceFacing == eState_Chasing)
        {
            const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
            if (targetCache.RetTargetInfo() && targetCache.RetTargetInfo()->m_fLastFacingTargetDP > fSTART_CHASING_DP)
                RecoverFromInterruption();
        }
    }

    void FreakBase::OnAmbient(const Fun_Runtime::cVectorip<cAnimParams *, 10> &aParams, float fAmbientTimer)
    {
        if (aParams.size())
        {
            ChangeState(eState_Ambient);
            m_fInActivityTimer = fAmbientTimer;
            m_pHost->ActivateAmbientAnimAgent(aParams);
        }
    }

    // CD2 0x824ADAA0: RuffKing's OnDetectedEnemy. An ambient freak only reacts once its ambient timer has run out; any
    // other takes the enemy as its target and chases at once if it already had a target or was moving to a point.
    void FreakBase::OnDetectedEnemy(CHARACTER::cCharacter *pEnemy, const Fun_Runtime::Vec3 &, cAIEvent *)
    {
        if (pEnemy && !IsSquadTargetCompulsory() && HasFlagsSetCurrentState(1))
        {
            if (m_nState == eState_Ambient)
            {
                if (m_fInActivityTimer < 0.0f)
                {
                    SetHostileTarget(pEnemy);
                    FaceTargetAndChangeState(eState_Alerted);
                }
            }
            else
            {
                bool bHadTarget = m_pHost->RetCharacter()->RetTarget() != 0;
                SetHostileTarget(pEnemy);
                if (bHadTarget || m_nState == eState_MoveTo)
                    ChangeState(eState_Chasing);
                else
                    FaceTargetAndChangeState(eState_Alerted);
            }
        }
    }

    // CD2 0x824ADBF0: a suspicious sound from the controller of a character this freak considers an enemy is promoted to
    // an enemy detection, provided the controller is not in its initial state.
    void FreakBase::OnHeardSuspiciousSound(CHARACTER::cCharacter *pSource, const Fun_Runtime::Vec3 &vPosition, cAIEvent *pEvent)
    {
        if (!pSource)
            return;
        // CD2 re-reads the controller after IsEnemy: the virtual call may change it, so the member is named twice.
        if (m_pHost->IsEnemy(pSource->m_pController) && !pSource->m_pController->IsInitialState())
            OnDetectedEnemy(pSource, vPosition, 0);
    }

    // CD2 0x824AD568: react to an explosion, a grenade or an agent's landing heard within its squared range.
    void FreakBase::TrySoundReaction(CHARACTER::cCharacter *pSource, cAIEvent *pEvent, const Fun_Runtime::Vec3 &vPosition)
    {
        if (!pEvent || !pSource)
            return;
        const float fDistanceSq = Fun_Runtime::LengthSq(vPosition - m_pHost->RetScriptPosition());
        float fMaxDistanceSq = 500.0f;
        float fReactionChance = 0.15f;
        eReactions nReaction;
        switch (pEvent->RetType())
        {
        case AIE_EXPLOSION_SOUND:
            nReaction = eExplosion;
            fMaxDistanceSq = 900.0f;
            break;
        case AIE_GRENADE_SOUND:
            nReaction = eGrenadeBounce;
            fMaxDistanceSq = 700.0f;
            break;
        case AIE_AGENT_LAND:
            nReaction = eAgentLanding;
            fReactionChance = 0.4f;
            break;
        default:
            return;
        }
        if (fDistanceSq > fMaxDistanceSq)
            return;
        StartReaction(pSource, vPosition, nReaction, 1, fReactionChance);
    }

    // CD2 0x824AD648: enter the reaction state, then hand the heard position and tuning to a reaction agent.
    void FreakBase::StartReaction(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &vReactionPos, eReactions nReaction,
        unsigned int nReactionFlags, float fReactionChance)
    {
        ChangeState(eState_Reaction);
        cAiPlayer *pHost = m_pHost;
        cReactionAgent *pAgent = pHost->RetCharacterBrain()->CreateAgent<cReactionAgent>();
        pAgent->SetReactionPos(vReactionPos);
        pAgent->SetReaction(nReaction);
        pAgent->SetReactionFlags(nReactionFlags);
        pHost->SetActiveAgent(pAgent);
        pAgent->SetReactionChance(fReactionChance);
    }

    // CD2 0x824AD6C0: the squad's compulsory prop wins; otherwise take the nearest acceptable player.
    bool FreakBase::AcquireNewTarget()
    {
        if (IsSquadTargetCompulsory())
            return SetTargetFromSquad();
        CHARACTER::cCharacterInterface *pPlayer = Ext_823F0830(m_pHost, 70.0f, RetMaxTargetHeightDelta(), true);
        if (pPlayer)
        {
            SetHostileTarget(pPlayer->RetCharacter());
            return true;
        }
        return SetTargetFromSquad();
    }

    // CD2 0x824AD820: leave the current target alone while it is alive and the change countdown runs, otherwise cache
    // the new one, make it the AI player's enemy and re-evaluate its info.
    void FreakBase::SetHostileTarget(CHARACTER::cCharacter *pTarget)
    {
        if (m_pHost->RetEnemy() && m_pHost->RetEnemy()->IsAlive() && m_fTargetChangeCountDown > 0.0f)
            return;
        if (pTarget)
        {
            cAiTargetCache &targetCache = m_pHost->m_TargetCache;
            Fun_Runtime::cScriptHost *pTargetHost = static_cast<Fun_Runtime::cScriptHost *>(pTarget);
            targetCache.SetTarget(pTargetHost, pTargetHost->RetScriptPosition(), 0xA003);
            m_pHost->SetEnemy(pTarget, 4);
            m_bIsTargetFromSquad = false;
            if (m_pHost->m_TargetCache.RetTargetInfo())
                Ext_82254AB8(m_pHost->m_TargetCache.RetTargetInfo());
        }
    }

    void FreakBase::OnDied(CHARACTER::cCharacter *, cAIEvent *)    {
        m_pHost->SetTriggerEventFlags(0);
        m_pHost->m_nPerceptionOptions = 0;
        ChangeState(eState_Null);
    }

    // CD2 0x824ADED8: move to the stored react-resupply point, raised a unit, or give up to Idle.
    void FreakBase::STATE_Enter_MoveTo()
    {
        Fun_Runtime::Vec3 vTarget;
        if (GetReactResupplyPoint(vTarget))
        {
            vTarget.y += 1.0f;
            m_pHost->SetMovementType(2);
            m_pHost->MoveTo(Fun_Runtime::OldVec3(vTarget.x, vTarget.y, vTarget.z), false, 2.0f, -1.0f);
        }
        else
            ChangeState(eState_Idle);
    }

    void FreakBase::STATE_Update_FollowRoute(float)
    {
        UpdateStuck();
    }

    void FreakBase::STATE_ReachedDestination_MoveTo(bool bSuccess)
    {
        if (bSuccess)
        {
            m_bReactResupplyPointSet = false;
            if (AcquireNewTarget())
                ChangeState(eState_Chasing);
            else
                ChangeState(eState_Idle);
        }
        else
            ChangeState(eState_MoveTo);
    }

    // CD2 0x824AE038: when the host's idle task is due, turn to a newly acquired target.
    void FreakBase::STATE_Update_Idle(float)
    {
        Kaim::CTimeManager &timeManager = Kaim::CTimeManager::GetInstance();
        if (timeManager.RequestPeriodic(cAiManager::Instance()->m_nIdleTaskID, *m_pHost->RetAIEntity())
            && AcquireNewTarget())
            FaceTargetAndChangeState(eState_Alerted);
    }

    // CD2 0x824AE548: circling runs at walking speed with a 5-unit radius and a 2-second stuck timeout.
    void FreakBase::STATE_Enter_Circling()
    {
        m_pHost->SetMovementType(1);
        cAiPlayer *pHost = m_pHost;
        cCircleAgent *pAgent = pHost->RetCharacterBrain()->CreateAgent<cCircleAgent>();
        pAgent->SetDistance(5.0f);
        pAgent->SetAdjustMovement(false);
        pAgent->SetStuckTimeout(2.0f);
        pAgent->SetDirectionLocked(false);
        pHost->SetActiveAgent(pAgent);
    }

    // CD2 0x824AE5C0: while circling, re-evaluate the target's availability when the host's circling task is due.
    void FreakBase::STATE_Update_Circling(float)
    {
        Kaim::CTimeManager &timeManager = Kaim::CTimeManager::GetInstance();
        if (timeManager.RequestPeriodic(cAiManager::Instance()->m_nCirclingTaskID, *m_pHost->RetAIEntity()))
            EvaluateTargetAvailability();
    }

    // CD2 0x824AE628: keep the last host position; when it has not moved, call OnStuck once the stuck timer expires.
    void FreakBase::UpdateStuck()
    {
        Fun_Runtime::Vec3 vPosition = m_pHost->RetScriptPosition();
        if (!vPosition.IsEqual(reinterpret_cast<const Fun_Runtime::OldVec3 &>(m_vLastPosition), 1.1920928955078125e-07f))
            m_vLastPosition = vPosition;
        else if (m_nStuckTimeout < RWS::Time::RetGameTime())
            OnStuck();
        else
            return;
        ResetStuckTimeout();
    }

    void FreakBase::STATE_Enter_FacingUp()
    {
        if (m_nStateToEnterOnceFacing && FaceTarget())
        {
            ChangeState(m_nStateToEnterOnceFacing);
            m_nStateToEnterOnceFacing = 0;
        }
    }

    // CD2 0x824AE758: while turning, enter the pending state once facing, else give up to Alerted/Idle.
    void FreakBase::STATE_Update_FacingUp(float)
    {
        if (FaceTarget())
        {
            if (m_nStateToEnterOnceFacing)
            {
                ChangeState(m_nStateToEnterOnceFacing);
                m_nStateToEnterOnceFacing = 0;
            }
            else
                ChangeState(eState_Alerted);
        }
        else if (!m_pHost->m_TargetCache.RetTargetInfo())
            ChangeState(eState_Idle);
    }

    void FreakBase::STATE_Enter_Detonate()
    {
        m_pHost->ActivateFullBodyAnimateAgent(0x1B59F, 0x14);
    }

    void FreakBase::OnFinishedReaction(bool)
    {
        RecoverFromInterruption();
    }

    // CD2 0x824AEF28: leaving PostSpawn unlocks the character's ownership.
    void FreakBase::STATE_Exit_PostSpawn()
    {
        if (m_pHost->RetCharacter())
            m_pHost->RetCharacter()->SetOwnerShipLocked(false);
    }

    void FreakBase::STATE_Enter_FollowRoute()
    {
        m_pHost->SetMovementType(2);
    }

    void FreakBase::STATE_ReachedDestination_FollowRoute(bool bSuccess)
    {
        if (!bSuccess)
            MoveToNextRouteNode();
        else
            OnReachedRouteWaypoint();
    }

    void FreakBase::OnReachedRouteEnd()
    {
        if (AcquireNewTarget())
            ChangeState(eState_Chasing);
        else
            ChangeState(eState_Idle);
    }

    // CD2 0x824AF3F8: resume a route or return to a target/idle when the interruption ends.
    void FreakBase::RecoverFromInterruption()
    {
        if (m_nNextRouteNode != 0xFFFF)
        {
            MoveToNextRouteNode();
            return;
        }
        if (m_bReactResupplyPointSet)
        {
            ChangeState(eState_MoveTo);
        }
        else if (m_pHost->RetCharacter()->RetTarget())
        {
            FaceTargetAndChangeState(eState_Chasing);
        }
        else
        {
            ChangeState(eState_Idle);
        }
    }

    // CD2 0x824AF4C8: true when this freak's squad spawn point holds a compulsory target that has spawned.
    bool FreakBase::IsSquadTargetCompulsory() const
    {
        CHARACTER::cCharacter *pCharacter = m_pHost->RetCharacter();
        AI::Squad *pSquad = pCharacter ? pCharacter->RetSquad() : 0;
        if (!pSquad)
            return false;
        return pSquad->GetSquadTarget() && pSquad->IsSquadTargetCompulsory();
    }

    inline cNonGameBase *FreakBase::GetTargetFromSquad() const
    {
        CHARACTER::cCharacter *pCharacter = m_pHost->RetCharacter();
        AI::Squad *pSquad = pCharacter ? pCharacter->RetSquad() : 0;
        if (pSquad)
            return pSquad->GetSquadTarget();
        return 0;
    }

    // CD2 0x824AF538 (RuffKing's SetTargetFromSquad): take the squad spawn point's spawned compulsory prop as the
    // hostile target, then chase it.
    bool FreakBase::SetTargetFromSquad()
    {
        cNonGameBase *pTarget = GetTargetFromSquad();
        if (!pTarget)
            return false;
        Fun_Runtime::cScriptHost *pTargetHost = pTarget;
        cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        targetCache.SetTarget(pTargetHost, pTargetHost->RetScriptPosition(), 0x8003);
        m_bIsTargetFromSquad = true;
        FaceTargetAndChangeState(eState_Chasing);
        return true;
    }

    // CD2 0x824B00C8: the active state's destination-reached callback gets the event's success byte.
    void FreakBase::OnDestinationReachedEvent(cReachedDestinationEvent *pEvent)
    {
        if (m_pCurrentState)
            m_pCurrentState->OnReachedDestination(*this, pEvent->m_bSuccess);
    }

    // CD2 0x824B0100: the reaction-finished virtual forwards the event's success byte.
    void FreakBase::OnReactionFinishedEvent(cFinishedReactionEvent *pEvent)
    {
        OnFinishedReaction(pEvent->m_bSuccess);
    }

    // CD2 0x824B0118: spawn the acid-sack effect, remember the attacker and arm the detonation.
    void FreakBase::OnAcidSackHit(CHARACTER::cCharacterInterface *pAttacker)
    {
        SpawnAcidSackVFX();
        m_pAcidSackAttacker = pAttacker;
        m_bTriggerAcidSackDetonation = true;
    }

    bool FreakBase::OnStuck()
    {
        switch (GetCurrentStateID())
        {
        case eState_FollowRoute:
            MoveToNextRouteNode();
            return true;
        case eState_MoveTo:
            ChangeState(eState_MoveTo);
            return true;
        }
        return false;
    }

    void FreakBase::OnRouteEvent(const cBasePatrolRouteEvent &routeEvent)
    {
        if (routeEvent.RetEventType() == 0)
            ChangeState(eState_Detonate);
    }

    // CD2 0x824B03E0: chase a near-side target, circle it otherwise.
    void FreakBase::EvaluateTargetAvailability()
    {
        cGameBase *pTarget = m_pHost->RetCharacter()->RetTarget();
        if (!pTarget)
            return;
        eTargetAvailability availability = CheckTargetAvailability(*pTarget);
        if (availability == eTarget_NearSideAvailable)
        {
            ChangeState(eState_Chasing);
            return;
        }
        if ((availability != eTarget_FarSideAvailable || !TryMoveToFarSideOfTarget(*pTarget))
            && m_nState != eState_Circling)
            ChangeState(eState_Circling);
    }

    const char *FreakBase::RetStringForState(unsigned char nState)
    {
        // CD2's table 0x832B6A98; the state names are the game's own strings (state 0's is ":X" in CD2's data).
        static const char * const s_StateNames[eState_FreakStateTotal] =
        {
            ":X",
            "eState_PostSpawn",
            "eState_Emerging",
            "eState_Unconscious",
            "eState_Alerted",
            "eState_Idle",
            "eState_Ambient",
            "eState_Chasing",
            "eState_Circling",
            "eState_H2HAttack",
            "eState_RushAttack",
            "eState_MoveTo",
            "eState_FacingUp",
            "eState_Detonate",
            "eState_React",
            "eState_FollowRoute"
        };
        if (nState < eState_FreakStateTotal)
            return s_StateNames[nState];
        return "INVALID STATE";
    }

    // CD2 0x824AF5F8: restart the stuck timer 1 second ahead.
    void FreakBase::ResetStuckTimeout()
    {
        m_nStuckTimeout = RWS::Time::RetGameTime() + 1000;
    }

    // CD2 0x824AF750: true when the cached target is already facing this freak; otherwise starts the turn.
    bool FreakBase::FaceTarget()
    {
        const cAiTargetInfo *pTargetInfo = m_pHost->m_TargetCache.RetTargetInfo();
        if (pTargetInfo)
        {
            if (pTargetInfo->IsFacingTarget())
                return true;
            m_pHost->Face(0.0f);
        }
        return false;
    }

    // CD2 0x824AF7B0: enter the state now when facing, else remember it and enter the facing-up state first.
    void FreakBase::FaceTargetAndChangeState(unsigned char nState)
    {
        if (FaceTarget())
        {
            m_nStateToEnterOnceFacing = 0;
            ChangeState(nState);
        }
        else
        {
            m_nStateToEnterOnceFacing = nState;
            ChangeState(eState_FacingUp);
        }
    }

    static RWS::CClassFactory::CRegistrar FreakBaseRegistrar(
        "FreakBase", FreakBase::MakeNew, 0x120, false);

    // CD2 0x82F93668: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar FreakBaseNPCBehaviourSMInheritRegistrar(
        AI::FreakBase::StaticCreateClass(), AI::NPCBehaviourSM::StaticCreateClass());

    // CD2 0x82F93720: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar FreakBaseSpawningRegistrar(
        FreakBase::StaticCreateClass(), FreakBase::SpawnFromPrototype);
}
