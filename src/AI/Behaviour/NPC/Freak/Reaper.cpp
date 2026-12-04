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
#include "AI/cAiTargetInfo.h"
#include "AI/Reaper.h"
#include "rws/classfactory.h"
#include "rws/time.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"

namespace AI
{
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

    // CD2 0x824B3058: try an attack first, otherwise run the base circling update.
    void Reaper::STATE_Update_Circling(float fDeltaTime)
    {
        if (!TryExecuteAttack())
            FreakBase::STATE_Update_Circling(fDeltaTime);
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

    // CD2 0x824B4A90: leaving the prop-pickup state releases both tracked targets.
    void Reaper::STATE_Exit_PropPickup()
    {
        m_pPickupTarget = 0;
        m_pPrevTarget = 0;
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
    void Reaper::ChangeState(unsigned char nState)
    {
        m_nStateTimeout = 0;
        NPCBehaviourSM::ChangeState(nState);
    }

    // CD2 0x824B6010: the cached target is present, facing this freak and visible.
    bool Reaper::HasLoSToTarget()
    {
        const cAiTargetInfo *pTargetInfo = m_pHost->m_TargetCache.RetTargetInfo();
        return pTargetInfo && pTargetInfo->m_bFacingTarget && pTargetInfo->m_bVisible;
    }

    // CD2 0x824B6468: start the hand-to-hand attack once facing the target.
    bool Reaper::TryHand2Hand(CHARACTER::cCharacter &)
    {
        FaceTargetAndChangeState(eState_H2HAttack);
        return true;
    }

    // CD2 0x824B6520: start the acid fire once facing the target.
    bool Reaper::TryAcidFire(CHARACTER::cCharacter &)
    {
        FaceTargetAndChangeState(eState_FiringAcid);
        return true;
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

    // CD2 0x824B7F50: 20.0 when the prototype allows jumping, 1.0 otherwise.
    float Reaper::RetMaxTargetHeightDelta() const
    {
        if (m_pReaperPrototype->m_bCanJump)
            return 20.0f;
        return 1.0f;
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
