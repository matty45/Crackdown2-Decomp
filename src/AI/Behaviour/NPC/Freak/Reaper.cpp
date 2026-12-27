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
#include "AI/FreakBase.h"
#include "AI/cAiPlayer.h"
#include "GameManagement/cGameModeManager.h"
#include "AI/cAiTargetInfo.h"
#include "AI/cAIEventManager.h"
#include "AI/Reaper.h"
#include "PHYSICS/cDynamicBody.h"
#include "CHARACTER/cActionManager.h"
#include "rws/classfactory.h"
#include "rws/time.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include <math.h>

namespace AI
{
    // Reaper.obj's own constant (Burn's MIN_RUSH_ATTACK_SPEED); CD2 0x824B6490 compares the target's 2D speed with it.
    static const float MIN_RUSH_ATTACK_SPEED = 4.0f;

    const Fun_Runtime::cClass *Reaper::ms_pReaperClass = &Reaper::StaticCreateClass();

    Reaper::Reaper() {}

    const Fun_Runtime::cClass &Reaper::RetClass() const
    {
        return *ms_pReaperClass;
    }

    RWS::CAttributeHandler *Reaper::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new ReaperPrototype(packet);
    }

    const char *Reaper::RetClassName() const
    {
        return "Reaper";
    }

    // CD2 0x824B26A8: placement factory; the constructor stays out of line (a tail call).
    RWS::CAttributeHandler *Reaper::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) Reaper(prototype);
        return 0;
    }

    bool Reaper::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pReaperClass->IsA(c);
    }

    // CD2 0x824B2A38: a mission-spawned reaper (object ID range 0x28000) that cannot jump emerges, everything else
    // starts in PostSpawn.
    void Reaper::OnEnter()
    {
        PlayFreakVOA();
        InitBehaviour();
        if ((m_pHost->RetCharacter()->m_nObjectID & 0xFFFF8000u) != 0x28000u || m_pReaperPrototype->m_bCanJump)
            ChangeState(eState_PostSpawn);
        else
        {
            SetSpawnAction(1);
            ChangeState(eState_Emerging);
        }
    }

    // CD2 0x824B2B08: subscribe the three jump character events, copy the prototype's jump flag to the brain, take
    // the acid cluster bomb, stagger the attack times, then reset the jump/alert flags and the landing matrix.
    void Reaper::InitBehaviour()
    {
        // The source filter is the host's script host; each argument list re-derives it, as CD2 reloads it per call.
        m_aJumpEventSubs[0] = SubscribeImmediate(0x8F,
            m_pHost ? static_cast<Fun_Runtime::cScriptHost *>(m_pHost) : 0, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_aJumpEventSubs[1] = SubscribeImmediate(0x29,
            m_pHost ? static_cast<Fun_Runtime::cScriptHost *>(m_pHost) : 0, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_aJumpEventSubs[2] = SubscribeImmediate(0x32,
            m_pHost ? static_cast<Fun_Runtime::cScriptHost *>(m_pHost) : 0, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pHost->RetCharacterBrain()->SetCanJump(m_pReaperPrototype->m_bCanJump);
        m_pHost->AddEquipmentDontEquip("WEPFRK10_AcidClusterBomb");
        RandomiseNextAttackTimes();
        FreakBase::InitBehaviour();
        m_bDoingPropAttackJump = false;
        m_bDoingSpawnJump = false;
        m_bSniper = false;
        m_bPlayAlertedLookUp = false;
        m_mtxForceTransformOnLanding.SetIdentity();
    }

    // CD2 0x824B2C30: the base's exit, then Reaper's own subscriptions, enemy and target.
    void Reaper::OnExit()
    {
        FreakBase::OnExit();
        if (m_pDestinationReachedSub)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pDestinationReachedSub);
            m_pDestinationReachedSub = 0;
        }
        if (m_aJumpEventSubs[0])
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_aJumpEventSubs[0]);
            m_aJumpEventSubs[0] = 0;
        }
        if (m_aJumpEventSubs[1])
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_aJumpEventSubs[1]);
            m_aJumpEventSubs[1] = 0;
        }
        if (m_aJumpEventSubs[2])
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_aJumpEventSubs[2]);
            m_aJumpEventSubs[2] = 0;
        }
        m_pHost->ClearEnemy();
        m_pHost->m_TargetCache.ClearTarget();
        m_pHost->RetCharacterBrain()->SetCanJump(false);
    }

    // CD2 0x824B2CD8: the replicated state carries the sniper bit and the target state, or a route node.
    void Reaper::OnEnterReplicatedState(unsigned char nReplicatedData)
    {
        InitBehaviour();
        if (nReplicatedData & 0x80)
        {
            m_bSniper = (nReplicatedData & 0x40) != 0;
            EnterStateCold(nReplicatedData & 0x3F);
        }
        else
        {
            // Copied, then masked in place: CD2 masks the incoming register (clrlwi 25), where the one-line
            // `= nReplicatedData & 0x7F` masks the zero-extended copy the other branch uses.
            m_nNextRouteNode = nReplicatedData;
            m_nNextRouteNode &= 0x7F;
            EnterStateCold(eState_FollowRoute);
        }
    }

    // CD2 0x824B2D68.
    unsigned char Reaper::GetStateReplicationInfo() const
    {
        unsigned char result = 0;
        if (m_nState == eState_FollowRoute)
        {
            if (m_nNextRouteNode != 0xFFFF)
                result = m_nNextRouteNode & 0x7F;
            return result;
        }
        result = (m_nState & 0x3F) | 0x80;
        if (m_bSniper)
            result |= 0x40;
        return result;
    }

    // CD2 0x824B2DB0: enter PropThrow once the freak is carrying something, unless it is already in a prop state.
    void Reaper::PreUpdateAllStates(float)
    {
        if (!m_pHost->RetCharacter()->RetActionManager().RetCharacterStateInfo().RetCarriedObject())
            return;
        if (m_nState == eState_PropPickup || m_nState == eState_PropThrow)
            return;
        if (m_nStateToEnterOnceFacing == eState_PropThrow)
            return;
        ChangeState(eState_PropThrow);
    }

    // CD2 0x824B3058: try an attack first, otherwise run the base circling update.
    void Reaper::STATE_Update_Circling(float fDeltaTime)
    {
        if (!TryExecuteAttack())
            FreakBase::STATE_Update_Circling(fDeltaTime);
    }

    // CD2 0x824B3150: the look-up attack data when flagged, otherwise a random alerted attack; then clear the flag.
    // CD2 0x824B30A8: an idle reaper turns on an attacker unless it is the squad's compulsory target or a
    // player-controlled gang-1 character.
    void Reaper::STATE_Attacked_Idle(CHARACTER::cCharacter *pAttacker, const Fun_Runtime::Vec3 &, cAIEvent *)
    {
        if (!pAttacker)
            return;
        if (IsSquadTargetCompulsory())
            return;
        AI::cAiPlayer *pController = pAttacker->RetAiPlayer();
        if (pController && pController->RetGangIndex() == 1)
            return;
        if (!pAttacker->RetPlayer())
            return;
        SetHostileTarget(pAttacker);
        ChangeState(eState_Chasing);
    }

    void Reaper::STATE_Enter_Alerted()
    {
        tFreakAttackAnimData data;
        if (m_bPlayAlertedLookUp)
            data = m_pReaperPrototype->m_LookUpData[0];
        else
            data = m_pReaperPrototype->RetRandomAlertedAnim();
        m_pHost->ActivateFullBodyAnimateAgent(data.m_nAnimID, 0x10, data.m_fBlendTime, data.m_fRate);
        m_bPlayAlertedLookUp = false;
    }

    // CD2 0x824B31F0: attack immediately if possible, else chase with a 3-second timeout.
    void Reaper::STATE_Enter_Chasing()
    {
        if (!TryExecuteAttack())
        {
            m_pHost->SetMovementType(2);
            m_pHost->Chase();
            ResetStuckTimeout();
            m_bNoPathToTarget = false;
            m_nStateTimeout = RWS::Time::RetGameTime() + 0xBB8;
        }
    }

    // CD2 0x824B35C0: a power attack that connected ends in Alerted; otherwise try the next attack.
    void Reaper::STATE_ReachedDestination_Chasing(bool)
    {
        if (m_bPowerAttackDidDamage)
        {
            FaceTargetAndChangeState(eState_Alerted);
            m_bPowerAttackDidDamage = false;
        }
        else
        {
            TryExecuteAttack();
        }
    }

    // CD2 0x824B3620: follow the target; without one, chase or fall back to idle. A reached target with both flags
    // starts the acid fire, otherwise the freak keeps facing it.
    void Reaper::STATE_Enter_Tracking()
    {
    }

    void Reaper::STATE_Enter_MovingNearTarget()
    {
    }

    void Reaper::STATE_Update_Tracking(float)
    {
        // Both failed tests share the continuation, so the source keeps them as one condition.
        if (!m_pHost->RetCharacter()->RetTargeting()->RetTarget() && !AcquireNewTarget())
        {
            ChangeState(eState_Idle);
            return;
        }
        bool bHadNoPath = m_bNoPathToTarget;
        m_bNoPathToTarget = false;
        if (!bHadNoPath && !m_bSniper)
        {
            FaceTargetAndChangeState(eState_Chasing);
            return;
        }
        const cAiTargetInfo *pTargetInfo = m_pHost->m_TargetCache.RetTargetInfo();
        if (pTargetInfo && pTargetInfo->m_bFacingTarget && pTargetInfo->m_bVisible)
            FaceTargetAndChangeState(eState_FiringAcid);
        else
            m_pHost->Face(0.0f);
    }

    // CD2 0x824B3ED0: the rush-attack animation from its data, on the data's attack bone.
    void Reaper::STATE_Enter_RushAttack()
    {
        tFreakAttackAnimData data = m_pReaperPrototype->m_RushAttackData[0];
        m_nAttackBone = data.m_nAttackBone;
        m_pHost->ActivateFullBodyAnimateAgent(data.m_nAnimID, 0x10, data.m_fBlendTime, data.m_fRate);
        ResetStuckTimeout();
    }

    // CD2 0x824B3F40: the firing-acid animation starts and the state gets a 3-second timeout.
    void Reaper::STATE_Enter_FiringAcid()
    {
        m_pHost->ActivateFullBodyAnimateAgent(0x84D8, 0x10);
        m_nStateTimeout = RWS::Time::RetGameTime() + 0xBB8;
    }

    // CD2 0x824B3FC0: a firing-acid state that outlives its timeout gives up and gives chase.
    void Reaper::STATE_Update_FiringAcid(float)
    {
        if (m_nStateTimeout != 0 && m_nStateTimeout < RWS::Time::RetGameTime())
            FaceTargetAndChangeState(eState_Chasing);
    }

    // CD2 0x824B4030: event 6 fires the acid burst from the standing launch bone; the end event leaves the state.
    void Reaper::STATE_AnimEvent_FiringAcid(unsigned char, int, short nEventID)
    {
        switch (nEventID)
        {
        case 6:
            m_nAttackBone = m_pReaperPrototype->m_nStandingAcidLaunchBone;
            FireAcidAtTarget();
            break;
        case -1:
            if (m_bSniper)
                ChangeState(eState_Tracking);
            else
                FaceTargetAndChangeState(eState_Chasing);
            break;
        }
    }

    // CD2 0x824B4178: keep facing the jump target while the launch is in progress, then run the stuck check.
    void Reaper::STATE_Update_JumpLaunch(float)
    {
        Fun_Runtime::Vec3 vTarget(m_vcJumpTarget.x, m_vcJumpTarget.y, m_vcJumpTarget.z);
        m_pHost->Face(0.0f, reinterpret_cast<const Fun_Runtime::OldVec3 &>(vTarget));
        UpdateStuck();
    }

    // CD2 0x824B4A90: leaving the prop-pickup state releases both tracked targets.
    void Reaper::STATE_Exit_PropPickup()
    {
        m_pPickupTarget = 0;
        m_pPrevTarget = 0;
    }

    // CD2 0x824B4B90: throw the object already in hand, or give up the throw and chase or idle.
    void Reaper::STATE_Enter_PropThrow()
    {
        if (!m_pHost->RetCharacter()->RetActionManager().RetCharacterStateInfo().RetCarriedObject())
        {
            if (m_pHost->RetCharacter()->RetTargeting()->RetTarget())
                FaceTargetAndChangeState(eState_Chasing);
            else
                ChangeState(eState_Idle);
            return;
        }
        m_pHost->Throw(0.0f);
    }

    // CD2 0x824B4C78: an ambient freak that is attacked turns on the attacker and gives chase.
    void Reaper::STATE_Attacked_Ambient(CHARACTER::cCharacter *pAttacker, const Fun_Runtime::Vec3 &, cAIEvent *)
    {
        SetHostileTarget(pAttacker);
        FaceTargetAndChangeState(eState_Chasing);
    }

    // CD2 0x824B4CC0: turn to the target, then pick up the prop if one is held.
    void Reaper::STATE_Update_FacingUp(float fDeltaTime)
    {
        // The stored base pointer is tested: converting to the derived type would add its -0x1C adjustment.
        if (FaceTarget() && m_pPickupTarget.m_pPtr)
            ChangeState(eState_PropPickup);
        else
            FreakBase::STATE_Update_FacingUp(fDeltaTime);
    }

    // CD2 0x824B5518: clear the state timeout, then the base state machine's change.
    IBehaviourState *Reaper::GetState(unsigned char stateIdx)
    {
        // CD2 0x824B4D38: one state per own eReaperState; JumpLand and PropAttack have no callbacks.
        static ReaperState s_States[eState_ReaperTotal - eState_FirstReaperState] =
        {
            ReaperState(&Reaper::STATE_Enter_Tracking, &Reaper::STATE_Update_Tracking, 0, 0, 0, 0, eFlags_CanChangeTarget | eFlags_CanReact),
            ReaperState(&Reaper::STATE_Enter_MovingNearTarget, 0, 0, 0, 0, 0, eFlags_CanChangeTarget | eFlags_CanReact),
            ReaperState(&Reaper::STATE_Enter_FiringAcid, &Reaper::STATE_Update_FiringAcid, 0, &Reaper::STATE_AnimEvent_FiringAcid, 0, 0, 0),
            ReaperState(&Reaper::STATE_Enter_LobbingAcid, 0, 0, 0, 0, 0, 0),
            ReaperState(0, &Reaper::STATE_Update_JumpLaunch, 0, 0, 0, 0, 0),
            ReaperState(0, &Reaper::STATE_Update_JumpInAir, 0, &Reaper::STATE_AnimEvent_JumpInAir, 0, 0, 0),
            ReaperState(0, 0, 0, 0, 0, 0, 0),
            ReaperState(&Reaper::STATE_Enter_Barge, 0, 0, 0, 0, 0, 0),
            ReaperState(&Reaper::STATE_Enter_PropPickup, &Reaper::STATE_Update_PropPickup, &Reaper::STATE_Exit_PropPickup, 0, 0, 0, 0),
            ReaperState(&Reaper::STATE_Enter_PropThrow, 0, 0, 0, 0, 0, 0),
            ReaperState(0, 0, 0, 0, 0, 0, 0)
        };
        if (stateIdx >= eState_ReaperTotal)
            return 0;
        if (stateIdx < eState_FirstReaperState)
            return FreakBase::GetState(stateIdx);
        return &s_States[stateIdx - eState_FirstReaperState];
    }

    void Reaper::ChangeState(unsigned char nState)
    {
        m_nStateTimeout = 0;
        NPCBehaviourSM::ChangeState(nState);
    }

    // CD2 0x824B5E68: the attack's minimum delay (prototype seconds) becomes a game-time deadline in milliseconds.
    // Attack 0 (the prop throw) also schedules attack 1, which shares its entry.
    void Reaper::UpdateNextAttackTime(eReaperAttack attack)
    {
        m_nNextAtkTimes[attack] = RWS::Time::RetGameTime()
            + (unsigned int)floorf(m_pReaperPrototype->m_fAtkMinDelay[attack] * 1000.0f);
        if (attack == eReaperAttack_PropThrow)
            m_nNextAtkTimes[1] = RWS::Time::RetGameTime()
                + (unsigned int)floorf(m_pReaperPrototype->m_fAtkMinDelay[1] * 1000.0f);
    }

    // CD2 0x824B5F40: seed every attack's next time within its minimum delay.
    void Reaper::RandomiseNextAttackTimes()
    {
        unsigned int nGameTime = RWS::Time::RetGameTime();
        for (int i = 0; i < 10; ++i)
            m_nNextAtkTimes[i] = nGameTime
                + Fun_Runtime::g_RandGen.Rand(
                    (unsigned int)floorf(m_pReaperPrototype->m_fAtkMinDelay[i] * 1000.0f) + 1);
    }

    // CD2 0x824B6010: the cached target is present, facing this freak and visible.
    bool Reaper::HasLoSToTarget()
    {
        const cAiTargetInfo *pTargetInfo = m_pHost->m_TargetCache.RetTargetInfo();
        return pTargetInfo && pTargetInfo->m_bFacingTarget && pTargetInfo->m_bVisible;
    }

    // CD2 0x824B6048: a slash jump needs a grounded target that is not mid-damage, not standing on a body and
    // facing this freak; it launches at the target's script position.
    bool Reaper::TryJumpSlash(CHARACTER::cCharacter &target)
    {
        if (!target.IsOnGround())
            return false;
        if (target.RetActionManager().RetCharacterStateInfo().m_flags[1] & 0x40)
            return false;
        if (target.m_pPhantom->RetStandingOnBody())
            return false;
        if (!m_pHost->m_TargetCache.RetTargetInfo()
            || !m_pHost->m_TargetCache.RetTargetInfo()->m_bFacingTarget)
            return false;
        JumpToPoint(target.RetScriptPosition(), CHARACTER::eReaperJump_Slash, true, false);
        return true;
    }

    // CD2 0x824B6118: the bomb jump checks the same target conditions as the slash jump.
    bool Reaper::TryJumpBomb(CHARACTER::cCharacter &target)
    {
        if (!target.IsOnGround())
            return false;
        if (target.RetActionManager().RetCharacterStateInfo().m_flags[1] & 0x40)
            return false;
        if (target.m_pPhantom->RetStandingOnBody())
            return false;
        if (!m_pHost->m_TargetCache.RetTargetInfo()
            || !m_pHost->m_TargetCache.RetTargetInfo()->m_bFacingTarget)
            return false;
        JumpToPoint(target.RetScriptPosition(), CHARACTER::eReaperJump_Bomb, true, false);
        return true;
    }

    // CD2 0x824B6390: barge only while closing on the target, and not while the local player is in state 8.
    bool Reaper::TryBarge(CHARACTER::cCharacter &)
    {
        if (m_fDistToTarget2DSq > m_fLastDistToTarget2DSq)
            return false;
        if (GameManagement::cGameModeManager::RetCurrentGameModeType() == GameManagement::eGM_CHorde)
            return false;
        FaceTargetAndChangeState(eState_Barge);
        return true;
    }

    // CD2 0x824B6400: lob acid only at a grounded target.
    bool Reaper::TryAcidLob(CHARACTER::cCharacter &target)
    {
        if (!target.IsOnGround())
            return false;
        FaceTargetAndChangeState(eState_LobbingAcid);
        return true;
    }

    // CD2 0x824B6468: start the hand-to-hand attack once facing the target.
    bool Reaper::TryHand2Hand(CHARACTER::cCharacter &)
    {
        FaceTargetAndChangeState(eState_H2HAttack);
        return true;
    }

    // CD2 0x824B6490: rush only a target that moves at least MIN_RUSH_ATTACK_SPEED and is already facing this freak.
    bool Reaper::TryRushAttack(CHARACTER::cCharacter &)
    {
        if (m_pHost->RetCharacter()->Ret2DAverageVelocity() < MIN_RUSH_ATTACK_SPEED)
            return false;
        if (!m_pHost->m_TargetCache.RetTargetInfo()
            || !m_pHost->m_TargetCache.RetTargetInfo()->m_bFacingTarget)
            return false;
        ChangeState(eState_RushAttack);
        return true;
    }

    // CD2 0x824B6520: start the acid fire once facing the target.
    bool Reaper::TryAcidFire(CHARACTER::cCharacter &)
    {
        FaceTargetAndChangeState(eState_FiringAcid);
        return true;
    }

    // CD2 0x824B7290: an animation end either resumes route movement, chases a live target or falls back to Idle.
    void Reaper::OnFullBodyAnimFinished()
    {
        switch (m_nState)
        {
        case eState_Emerging:
            if (m_bReactResupplyPointSet)
                ChangeState(eState_MoveTo);
            else
                ChangeState(eState_Idle);
            break;
        case eState_Alerted:
        case eState_H2HAttack:
        case eState_FiringAcid:
            if (m_pHost->RetCharacter()->RetTargeting()->RetTarget())
                FaceTargetAndChangeState(eState_Chasing);
            else
                ChangeState(eState_Idle);
            break;
        }
        if (m_nState == eState_Detonate)
            ChangeState(eState_Null);
    }

    // CD2 0x824B6548: drop the cached target and restart the chase or fall back to idle.
    void Reaper::OnTargetLost()
    {
        m_pHost->m_TargetCache.ClearTarget();
        m_fLastDistToTarget2DSq = 0.0f;
        m_fDistToTarget2DSq = 0.0f;
        m_fHeightDeltaTarget = 0.0f;
        if (AcquireNewTarget())
            FaceTargetAndChangeState(eState_Alerted);
        else
            ChangeState(eState_Idle);
    }

    // CD2 0x824B69F0: the jump, barge and attack character events, then FreakBase's handling.
    void Reaper::OnCharacterEvent(unsigned char eEventType, unsigned char eEventSubType, unsigned char eEvent)
    {
        if (eEventType == 5 && eEventSubType == 1)
            OnJumpCEvent(eEvent);
        else if (eEventType == 5 && eEventSubType == 15)
        {
            if (eEvent == 3 || eEvent == 4)
                FaceTargetAndChangeState(eState_Alerted);
        }
        else if (eEventType == 3 && eEventSubType == 13)
        {
            if (eEvent == 3 || eEvent == 4)
                FaceTargetAndChangeState(eState_Alerted);
        }
        else if (eEventType == 2 && eEventSubType == 13)
        {
            if (eEvent == 3 || eEvent == 4)
                FaceTargetAndChangeState(eState_Chasing);
        }
        else if (eEventType == 6 && eEventSubType == 19 && eEvent == 1)
            m_bPowerAttackDidDamage = true;
        FreakBase::OnCharacterEvent(eEventType, eEventSubType, eEvent);
    }

    // CD2 0x824B7488: re-use the previous character target, otherwise acquire one; then enter PropThrow.
    void Reaper::OnPickedUpObject()
    {
        cGameBase *pPrevTarget = m_pPrevTarget;
        if (pPrevTarget && pPrevTarget->IsA(*CHARACTER::cCharacter::ms_pcCharacterClass))
        {
            SetHostileTarget(static_cast<CHARACTER::cCharacter *>(pPrevTarget));
            FaceTargetAndChangeState(eState_PropThrow);
            return;
        }
        if (AcquireNewTarget())
            FaceTargetAndChangeState(eState_PropThrow);
        else
            ChangeState(eState_PropThrow);
    }

    // CD2 0x824B7F50: 20.0 when the prototype allows jumping, 1.0 otherwise.
    float Reaper::RetMaxTargetHeightDelta() const
    {
        if (m_pReaperPrototype->m_bCanJump)
            return 20.0f;
        return 1.0f;
    }

    // CD2 0x824B7F78: the pickup target's position, raised half a unit; the origin when there is no target.
    Fun_Runtime::Vec3 Reaper::RetPickupTargetPosition() const
    {
        if (!static_cast<PHYSICS::cDynamicBody *>(m_pPickupTarget))
            return Fun_Runtime::Vec3(Fun_Runtime::ZeroVec);
        Fun_Runtime::Vec3 vPos = static_cast<PHYSICS::cDynamicBody *>(m_pPickupTarget)->RetScriptPosition();
        return Fun_Runtime::Vec3(vPos.x, vPos.y + 0.5f, vPos.z);
    }

    // CD2 0x824B8050: Reaper's own state names first, then FreakBase's. CD2 inlines the base body here
    // (FreakBase::RetStringForState is inline in its header), so its table is repeated and folds with the base's copy.
    const char *Reaper::RetStringForState(unsigned char nState)
    {
        static const char * const s_FreakStateNames[eState_FreakStateTotal] =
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
        static const char * const s_ReaperStateNames[eState_ReaperTotal - eState_Tracking] =
        {
            "eState_Tracking",
            "eState_MovingNearTarget",
            "eState_FiringAcid",
            "eState_LobbingAcid",
            "eState_JumpLaunch",
            "eState_JumpInAir",
            "eState_JumpLand",
            "eState_Barge",
            "eState_PropPickup",
            "eState_PropThrow",
            "eState_PropAttack"
        };
        if (nState >= eState_Tracking && nState < eState_ReaperTotal)
            return s_ReaperStateNames[nState - eState_Tracking];
        if (nState < eState_FreakStateTotal)
            return s_FreakStateNames[nState];
        return "INVALID STATE";
    }

    static RWS::CClassFactory::CRegistrar ReaperRegistrar(
        "Reaper", Reaper::MakeNew, 0x220, false);

    Fun_Runtime::cClass &Reaper::StaticCreateClass()
    {
        static Fun_Runtime::cClass *ReaperClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "Reaper", 0x220);
        return *ReaperClass;
    }

    // CD2 0x82F93ED8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar ReaperFreakBaseInheritRegistrar(
        AI::Reaper::StaticCreateClass(), AI::FreakBase::StaticCreateClass());

    // CD2 0x82F93F90: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar ReaperSpawningRegistrar(
        Reaper::StaticCreateClass(), Reaper::SpawnFromPrototype);
}


