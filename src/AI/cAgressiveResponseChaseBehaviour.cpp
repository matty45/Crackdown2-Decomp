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
#include "AI/cAgressiveResponseBase.h"
#include "AI/cAgressiveResponseChaseBehaviour.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include "AI/cAiTargetInfo.h"
#include "AI/cAIEventManager.h"
#include "AI/AIUtil.h"
#include "AI/cExitVehicleAgent.h"
#include "AI/cCoverAgent.h"
#include "Vehicle/cVehicle.h"

namespace AI
{
    const Fun_Runtime::cClass *cAgressiveResponseChaseBehaviour::ms_pcAgressiveResponseChaseBehaviourClass = &cAgressiveResponseChaseBehaviour::StaticCreateClass();

    RWS::CAttributeHandler *cAgressiveResponseChaseBehaviour::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAgressiveResponseChaseBehaviourPrototype(packet);
    }

    const Fun_Runtime::cClass &cAgressiveResponseChaseBehaviour::RetClass() const
    {
        return *ms_pcAgressiveResponseChaseBehaviourClass;
    }

    const char *cAgressiveResponseChaseBehaviour::RetClassName() const
    {
        return "cAgressiveResponseChaseBehaviour";
    }

    RWS::CAttributeHandler *cAgressiveResponseChaseBehaviour::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cAgressiveResponseChaseBehaviour(pPrototype);
        return 0;
    }

    bool cAgressiveResponseChaseBehaviour::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgressiveResponseChaseBehaviourClass->IsA(c);
    }

    static RWS::CClassFactory::CRegistrar cAgressiveResponseChaseBehaviourRegistrar(
        "cAgressiveResponseChaseBehaviour", cAgressiveResponseChaseBehaviour::MakeNew, 0x140, false);

    Fun_Runtime::cClass &cAgressiveResponseChaseBehaviour::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAgressiveResponseChaseBehaviourClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "cAgressiveResponseChaseBehaviour", 0x140);
        return *cAgressiveResponseChaseBehaviourClass;
    }

    unsigned int cAgressiveResponseChaseBehaviour::RetTargetingFlags() const
    {
        return 0x4006;
    }

    void cAgressiveResponseChaseBehaviour::OnExit()
    {
        if (m_pVehicleCollisionSub)
            m_pVehicleCollisionSub = cAIEventManager::ms_pEventManager->Unsubscribe(m_pVehicleCollisionSub);
        if (m_pSubscription)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscription);
            m_pSubscription = 0;
        }
        if (m_pSubscription2)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscription2);
            m_pSubscription2 = 0;
        }
        if (m_pSubscription3)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscription3);
            m_pSubscription3 = 0;
        }
    }

    void cAgressiveResponseChaseBehaviour::OnDied(CHARACTER::cCharacter *, cAIEvent *)
    {
        m_pHost->SetTriggerEventFlags(0);
        ChangeState(eState_Null);
        if (m_pSubscription)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscription);
            m_pSubscription = 0;
        }
    }

    void cAgressiveResponseChaseBehaviour::PostUpdateAllStates(float)
    {
        if (m_nState && LookForCover())
            ChangeState(eState_MoveToCover);
    }

    void cAgressiveResponseChaseBehaviour::EnterChasing()
    {
        cChaseBehaviour::EnterChasing();
        CHARACTER::cCharacter *pCharacter = m_pHost->RetCharacter();
        Vehicle::cVehicle *pVehicle = pCharacter->RetVehicle();
        if (pVehicle && pVehicle->IsAPoliceVehicle())
            pVehicle->ActivatePoliceLights(true);
    }

    void cAgressiveResponseChaseBehaviour::EnterGettingOut()
    {
        cAiPlayer *pHost = m_pHost;
        if (pHost->RetCharacter()->RetActionManager().RetCharacterStateInfo().m_flags[1] & 0x40)
        {
            pHost->SetActiveAgent(pHost->RetCharacterBrain()->CreateAgent<cExitVehicleAgent>());
        }
    }

    void cAgressiveResponseChaseBehaviour::ExitGettingOut()
    {
        m_bTargetLocked = false;
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateEngagingCircle(float)
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo())
        {
            cAiTargetInfo *pTargetInfo = targetCache.RetTargetInfo();
            bool bCanEngage = !pTargetInfo->m_bPrimaryFireTooClose && pTargetInfo->m_bPrimaryFirePathClear &&
                              pTargetInfo->m_bPrimaryFireAreaClear && !pTargetInfo->m_bPrimaryFireBlocked;
            if (bCanEngage)
                ChangeState(eState_Engaging);
        }
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateEngagingAdvance(float)
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo())
        {
            cAiTargetInfo *pTargetInfo = targetCache.RetTargetInfo();
            float fDistanceSq = pTargetInfo->RetDistanceSq();
            if (fDistanceSq < m_fCurrentGoalDistanceSq)
                ChangeState(eState_Engaging);
            else if (fDistanceSq > m_pARCBProto->m_fOnFootMaxDesirableRangeSq)
                ChangeState(eState_MoveAdvance);
        }
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateMoveAdvance(float)
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo())
        {
            cAiTargetInfo *pTargetInfo = targetCache.RetTargetInfo();
            if (pTargetInfo->m_bVisible && pTargetInfo->RetDistanceSq() < m_fCurrentGoalDistanceSq)
                ChangeState(eState_Engaging);
        }
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateMoveRetreat(float)
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo() && targetCache.RetTargetInfo()->RetDistanceSq() > m_fCurrentGoalDistanceSq)
            ChangeState(eState_Engaging);
    }

    void cAgressiveResponseChaseBehaviour::ExitMoveToCover()
    {
        if (!m_bTransitioningToCover)
            m_pCoverPoint = 0;
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateIdleInVehicle(float)
    {
        unsigned char flags = m_pHost->RetCharacter()->RetActionManager().RetCharacterStateInfo().m_flags[1];
        bool bFlagsSet = (flags & 0x40) && (flags & 0x20);
        if (bFlagsSet)
        {
            if (m_fEnteredVehicleTime + 5.0f < RetGameTime())
                ChangeState(eState_DrivingTraffic);
        }
        else
        {
            ChangeState(eState_DrivingTraffic);
        }
    }

    void cAgressiveResponseChaseBehaviour::EnterEngagingFromCover()
    {
        cCoverAgent *pAgent = m_pHost->RetCharacterBrain()->CreateAgent<cCoverAgent>();
        pAgent->SetAttributes(10, 10, 2, 4);
        cCoverAgent::ActivateAgent(m_pHost, m_pCoverPoint);
    }

    void cAgressiveResponseChaseBehaviour::ExitEngagingFromCover()
    {
        m_pCoverPoint = 0;
    }

    void cAgressiveResponseChaseBehaviour::ExitMoveRetreat()
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo())
            targetCache.RetTargetInfo()->SetFlags(RetTargetingFlags());
    }

    void cAgressiveResponseChaseBehaviour::EnterIdleOccluded()
    {
        m_pHost->PlayGenericFullBodyAnimation(0xC35CB, 0x10);
    }

    void cAgressiveResponseChaseBehaviour::OnUpdateIdleOccluded(float)
    {
        const cAiTargetCache &targetCache = m_pHost->m_TargetCache;
        if (targetCache.RetTargetInfo() && targetCache.RetTargetInfo()->m_bVisible)
            ChangeState(eState_Engaging);
    }

    void cAgressiveResponseChaseBehaviour::EnterIdleGuard()
    {
        ClearTargetAndEnemy();
        m_pHost->SetTriggerEventFlags(0xFF);
    }

    void cAgressiveResponseChaseBehaviour::OnCharacterEvent(unsigned char nEventType, unsigned char, unsigned char nEvent)
    {
        if (nEventType == 1 && (nEvent == 3 || nEvent == 4 || nEvent == 2))
            OnFullbodyAnimFinishedOrInterrupted();
    }

    void cAgressiveResponseChaseBehaviour::OnTargetLost()
    {
        if (m_nState < eState_ARCBFirstState)
            ChangeState(eState_DrivingTraffic);
        else
            ChangeState(eState_IdleGuard);
    }

    void cAgressiveResponseChaseBehaviour::OnTargetAcquired()
    {
        m_pHost->SetTriggerEventFlags(0xBF);
        if (m_nState < eState_ARCBFirstState)
        {
            if (m_bFollowMode)
                ChangeState(eState_Follow);
            else
                ChangeState(eState_Chasing);
        }
        else
        {
            if (m_pHost->RetCharacter()->RetActionManager().RetCharacterStateInfo().m_flags[1] & 0x40
                && m_pHost->RetCharacter()->RetVehicle())
                ChangeState(eState_GettingOutOfVehicle);
            else
                ChangeState(eState_Engaging);
        }
    }

    // CD2 0x82F99460: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAgressiveResponseChaseBehaviourcAgressiveResponseBaseInheritRegistrar(
        AI::cAgressiveResponseChaseBehaviour::StaticCreateClass(), AI::cAgressiveResponseBase::StaticCreateClass());

    // CD2 0x82F99518: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAgressiveResponseChaseBehaviourSpawningRegistrar(
        cAgressiveResponseChaseBehaviour::StaticCreateClass(), cAgressiveResponseChaseBehaviour::SpawnFromPrototype);
}
