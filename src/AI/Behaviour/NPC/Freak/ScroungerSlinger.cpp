// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cAiPlayer.h"
#include "CHARACTER/controllerevents.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/Scrounger.h"
#include "AI/ScroungerSlinger.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include <new>

namespace AI
{
    const Fun_Runtime::cClass *ScroungerSlinger::ms_pScroungerSlingerClass = &ScroungerSlinger::StaticCreateClass();

    RWS::CAttributeHandler *ScroungerSlinger::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) ScroungerSlinger;
        return 0;
    }

    const Fun_Runtime::cClass &ScroungerSlinger::RetClass() const
    {
        return *ms_pScroungerSlingerClass;
    }

    RWS::CAttributeHandler *ScroungerSlinger::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new ScroungerSlingerPrototype(packet);
    }

    const char *ScroungerSlinger::RetClassName() const
    {
        return "ScroungerSlinger";
    }

    bool ScroungerSlinger::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pScroungerSlingerClass->IsA(c);
    }

    static RWS::CClassFactory::CRegistrar ScroungerSlingerRegistrar(
        "ScroungerSlinger", ScroungerSlinger::MakeNew, 0x140, false);

    Fun_Runtime::cClass &ScroungerSlinger::StaticCreateClass()
    {
        static Fun_Runtime::cClass *ScroungerSlingerClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "ScroungerSlinger", 0x140);
        return *ScroungerSlingerClass;
    }

    // CD2 0x82F94B80: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar ScroungerSlingerScroungerInheritRegistrar(
        AI::ScroungerSlinger::StaticCreateClass(), AI::Scrounger::StaticCreateClass());

    // CD2 0x82F94C38: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar ScroungerSlingerSpawningRegistrar(
        ScroungerSlinger::StaticCreateClass(), ScroungerSlinger::SpawnFromPrototype);

    // CD2 0x824BEDC8: the Slinger-only Retreating state (0x13) re-evaluates which combat state to be in.
    void ScroungerSlinger::STATE_Update_Retreating(float)
    {
        DetermineCombatState();
    }

    void ScroungerSlinger::InitBehaviour()
    {
        FreakBase::InitBehaviour();
        m_bSniper = false;
        m_pHost->AddEquipmentDontEquip("WEPFRK10_AcidClusterBomb");
    }

    void ScroungerSlinger::EnterStateCold(unsigned char nState)
    {
        if (nState >= 0x11)
            nState = eState_Idle;
        if (nState >= 0x10)
            nState = eState_Idle;
        FreakBase::EnterStateCold(nState);
    }

    unsigned char ScroungerSlinger::GetStateReplicationInfo() const
    {
        unsigned char nState = m_nState;
        unsigned char nInfo = 0;
        if (nState == eState_FollowRoute)
        {
            if (m_nNextRouteNode != 0xFFFF)
                nInfo = (unsigned char)(m_nNextRouteNode & 0x7F);
            return nInfo;
        }
        nInfo = (unsigned char)((nState & 0x3F) | 0x80);
        if (m_bSniper)
            nInfo |= 0x40;
        return nInfo;
    }

    IBehaviourState *ScroungerSlinger::GetState(unsigned char stateIdx)
    {
        // CD2 0x824BE908: the Slinger's own states follow Scrounger's.
        static SlingerState s_States[eState_SlingerTotal - eState_FirstSlingerState] =
        {
            SlingerState(&ScroungerSlinger::STATE_Enter_Slinging, &ScroungerSlinger::STATE_Update_Slinging, 0, &ScroungerSlinger::STATE_AnimEvent_Slinging, 0, 0, 0),
            SlingerState(0, &ScroungerSlinger::STATE_Update_Tracking, 0, 0, 0, 0, 0),
            SlingerState(&ScroungerSlinger::STATE_Enter_Retreating, &ScroungerSlinger::STATE_Update_Retreating, 0, 0, 0, 0, 0),
            SlingerState(&ScroungerSlinger::STATE_Enter_Lobbing, 0, 0, 0, 0, 0, 0)
        };
        if (stateIdx >= eState_SlingerTotal)
            return 0;
        if (stateIdx < eState_FirstSlingerState)
            return Scrounger::GetState(stateIdx);
        return &s_States[stateIdx - eState_FirstSlingerState];
    }

    void ScroungerSlinger::STATE_AnimEvent_Slinging(unsigned char, int, short nEventID)
    {
        if (nEventID == 7)
        {
            FireAcidAtTarget();
            return;
        }
        if (nEventID == -1)
        {
            DetermineCombatState();
            m_nSlingTimeout = 0;
        }
    }

    void ScroungerSlinger::STATE_Update_Chasing(float fDeltaTime)
    {
        DetermineCombatState();
        Scrounger::STATE_Update_Chasing(fDeltaTime);
    }

    void ScroungerSlinger::STATE_Update_Tracking(float)
    {
        m_pHost->Face(0.0f);
        DetermineCombatState();
    }

    void ScroungerSlinger::OnFullBodyAnimFinished()
    {
        int nState = GetCurrentStateID();
        if (nState == eState_Alerted || nState == 0x14)
            DetermineCombatState();
        Scrounger::OnFullBodyAnimFinished();
    }

    void ScroungerSlinger::OnDetectedEnemy(CHARACTER::cCharacter *pEnemy, const Fun_Runtime::Vec3 &vPosition, cAIEvent *pEvent)
    {
        if (m_nState == eState_MoveTo)
            return;
        FreakBase::OnDetectedEnemy(pEnemy, vPosition, pEvent);
    }

    void ScroungerSlinger::OnHeardSuspiciousSound(CHARACTER::cCharacter *pSource, const Fun_Runtime::Vec3 &vPosition, cAIEvent *pEvent)
    {
        int nState = GetCurrentStateID();
        if (nState == eState_MoveTo)
            return;
        if (nState != 0x12)
        {
            FreakBase::OnHeardSuspiciousSound(pSource, vPosition, pEvent);
            return;
        }
        TrySoundReaction(pSource, pEvent, vPosition);
    }

    void ScroungerSlinger::OnCharacterEvent(unsigned char eEventType, unsigned char eEventSubType, unsigned char eEvent)
    {
        if (eEventType == CHARACTER::eCET_Equipment && eEventSubType == CHARACTER::eCEST_Thrown
            && eEvent == CHARACTER::eCE_Finished)
            DetermineCombatState();
        FreakBase::OnCharacterEvent(eEventType, eEventSubType, eEvent);
    }
}
