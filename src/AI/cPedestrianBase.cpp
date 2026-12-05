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
#include "AI/NPCBehaviour.h"
#include "AI/cPedestrianBase.h"
#include "rws/classfactory.h"
#include "AI/BehaviourClassID.h"
#include "AI/cAiPlayer.h"
#include "AI/cAIEventManager.h"
#include "CHARACTER/cCharacter.h"
#include "Equip/cCWSatchelCharge.h"
#include "rws/msg.h"
#include "Sim/cTimeOfDay.h"
#include "Trigger/cTriggerManager.h"
#include "cd2/memory.h"
#include <new>

namespace AI
{
    Fun_Runtime::cClass &cPedestrianBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cPedestrianBaseClass =
            new Fun_Runtime::cClass(g_nBehaviourClassID++, "cPedestrianBase", 0x120);
        return *cPedestrianBaseClass;
    }

    const Fun_Runtime::cClass *cPedestrianBase::ms_pcPedestrianBaseClass = &cPedestrianBase::StaticCreateClass();
    const float cPedestrianBase::m_fReactTimer = 8.0f;
    bool cPedestrianBase::m_bIsNight;

    RWS::CAttributeHandler *cPedestrianBase::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cPedestrianBase;
        return 0;
    }

    cPedestrianBase::cPedestrianBase()
        : m_nState(eNull), m_nReactFinState(eFleeing), m_nUnknownE4(0), m_nUnknownE8(0), m_nUnknownEC(0),
          m_vReactionPoint(Fun_Runtime::ZeroVec), m_vVelocity(Fun_Runtime::ZeroVec),
          m_nInitialEdge(0xFFFFFFFF), m_nStoredCollisionFilterInfo(0), m_fCurrentTimer(m_fReactTimer),
          m_bPanicRun(false), m_bAmbEventHasObject(false), m_bDoReactions(true)
    {
    }

    void cPedestrianBase::HandleEvents(RWS::CMsg &pMsg)
    {
        RWS::CRegisteredMsgs *pId = pMsg.Id;
        if (pId == iMsgTODDawn)
            m_bIsNight = false;
        if (pId == iMsgTODDusk)
            m_bIsNight = true;
    }

    // CD2 0x824A9428. Work in progress: the host brain's field at +0x70 and the rate call at 0x82C61298 are not
    // modelled yet; the subscriptions, trigger flags and time-of-day phase logic are.
    void cPedestrianBase::EnterCold()
    {
        m_nUnknownE4 = SubscribeImmediate(0x2B, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_nUnknownE8 = SubscribeImmediate(2, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_nUnknownEC = SubscribeImmediate(3, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pHost->SetTriggerEventFlags(0xBF);
        m_pHost->m_nPerceptionOptions = 0x41;
        LinkMsg(iMsgTODDawn, 0, 0x8000);
        LinkMsg(iMsgTODDusk, 0, 0x8000);
        Sim::cTimeOfDay *pTime = Sim::cTimeOfDay::ms_pInstance;
        const bool bDay = pTime->IsDayTime();
        m_bPanicRun = false;
        m_bAmbEventHasObject = false;
        m_bIsNight = !bDay;
    }

    void cPedestrianBase::vf96(unsigned char nState)
    {
        EnterCold();
        if (nState == 8)
            nState = 1;
        ChangeState(nState);
    }

    void cPedestrianBase::OnTransitionFromCrowd(unsigned char nMode)
    {
        if (nMode == 1)
            ChangeState(2);
    }

    void cPedestrianBase::OnDied(CHARACTER::cCharacter *pKiller, cAIEvent *pEvent)
    {
        OnExit();
        if (pKiller && pKiller->RetAiPlayer())
            Trigger::cTriggerManager::Instance().NotifyEvent(Trigger::eTriggerEvent_NearbyCivilianWasKilledByNPC);
    }

    void cPedestrianBase::ChangeState(char nState)
    {
        vf99(m_nState);
        m_pHost->RetCharacterBrain()->ClearActiveAgent();
        m_nState = nState;
        vf98(nState);
    }

    void cPedestrianBase::vf98(char nState)
    {
        switch (nState)
        {
        case eWandering:
            vf104();
            break;
        case eFleeing:
            vf105();
            break;
        case eFleeingToCar:
            vf106();
            break;
        case eFleeingDriving:
            vf107();
            break;
        case eTrafficDriving:
            vf108();
            break;
        case eAmbient:
            vf109();
            break;
        case ePatrol:
            vf110();
            break;
        }
    }

    void cPedestrianBase::OnExit()
    {
        if (m_nUnknownE4)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_nUnknownE4);
            m_nUnknownE4 = 0;
        }
        if (m_nUnknownE8)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_nUnknownE8);
            m_nUnknownE8 = 0;
        }
        if (m_nUnknownEC)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_nUnknownEC);
            m_nUnknownEC = 0;
        }
        UnLinkMsg(iMsgTODDawn);
        UnLinkMsg(iMsgTODDusk);
        m_nState = eNull;
        m_pHost->RetCharacterBrain()->ClearActiveAgent();
        m_pHost->ClearEnemy();
        m_pHost->m_TargetCache.ClearTarget();
    }

    void cPedestrianBase::OnAttacked(CHARACTER::cCharacter *pAttacker, const Fun_Runtime::Vec3 &vPosition, cAIEvent *)
    {
        if ((unsigned char)m_nState == eWandering || (unsigned char)m_nState == eAmbient)
        {
            m_pHost->m_TargetCache.SetTarget(pAttacker, vPosition, 1);
            ChangeState(eFleeing);
        }
    }

    void cPedestrianBase::OnAttachSatchelCharge(Equip::cCWSatchelCharge *pSatchel)
    {
        if (pSatchel && !pSatchel->RetNextAttached())
        {
            StartReaction(eFleeing, pSatchel->RetScriptPosition(), 5, 9, 0);
            m_bPanicRun = true;
        }
    }

    const Fun_Runtime::cClass &cPedestrianBase::RetClass() const
    {
        return *ms_pcPedestrianBaseClass;
    }

    bool cPedestrianBase::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPedestrianBaseClass->IsA(c);
    }

    const char *cPedestrianBase::RetClassName() const
    {
        return "cPedestrianBase";
    }

    static RWS::CClassFactory::CRegistrar cPedestrianBaseRegistrar(
        "cPedestrianBase", cPedestrianBase::MakeNew, 0x120, false);

    // CD2 0x82F929B0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cPedestrianBaseNPCBehaviourInheritRegistrar(
        AI::cPedestrianBase::StaticCreateClass(), AI::NPCBehaviour::StaticCreateClass());

    // CD2 0x82F92A68: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cPedestrianBaseSpawningRegistrar(
        cPedestrianBase::StaticCreateClass(), cPedestrianBase::SpawnFromPrototype);
}
