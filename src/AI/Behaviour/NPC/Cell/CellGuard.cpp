// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/BehaviourClassID.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "gom/proto_registrar.h"
#include "AI/CellGuard.h"
#include "AI/CellGuardPrototype.h"
#include "AI/cAIEventManager.h"
#include "AI/cAiPlayer.h"
#include "AI/cAiTargetInfo.h"
#include "rws/classfactory.h"

namespace AI
{
    RWS::CAttributeHandler *CellGuard::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new CellGuardPrototype(packet);
    }

    const char *CellGuard::RetClassName() const
    {
        return "CellGuard";
    }

    Fun_Runtime::cClass &CellGuard::StaticCreateClass()
    {
        static Fun_Runtime::cClass *CellGuardClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "CellGuard", 0x1A0);
        return *CellGuardClass;
    }

    const Fun_Runtime::cClass *CellGuard::ms_pCellGuardClass = &CellGuard::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar CellGuardNPCArmedBehaviourInheritRegistrar(
        CellGuard::StaticCreateClass(), NPCArmedBehaviour::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar CellGuardRegistrar(
        "CellGuard", CellGuard::MakeNew, 0x1A0, false);

    // CD2 0x82F95B88: class descriptor and placement factory.
    static GOM::cProtoRegistrar CellGuardSpawningRegistrar(
        CellGuard::StaticCreateClass(), CellGuard::SpawnFromPrototype);

    RWS::CAttributeHandler *CellGuard::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) CellGuard;
        return 0;
    }

    const Fun_Runtime::cClass &CellGuard::RetClass() const
    {
        return *ms_pCellGuardClass;
    }

    unsigned char CellGuard::GetStateReplicationInfo() const
    {
        if (m_NextState == eNULL)
            return m_CurrentState;
        return m_NextState;
    }

    void CellGuard::OnReplicatedEnter(unsigned char nState)
    {
        if (nState == eDEAD)
        {
            m_CurrentState = eDEAD;
            m_NextState = eDEAD;
        }
        else
        {
            OnEnter();
            m_CurrentState = eSetupState;
            m_StatePosition = eEnter;
            UpdateState(0.0f);
            m_NextState = static_cast<eStates>(nState);
        }
    }

    unsigned char CellGuard::CanEngage() const
    {
        const cAiTargetInfo *pTargetInfo = m_pHost->m_TargetCache.m_pTargetInfo;
        return !pTargetInfo || pTargetInfo->CanPrimaryFire(1.0f);

    }

    void CellGuard::RestoreState()
    {
        if (m_StoredState == eAmbientEvent)
            m_StoredState = eSetupState;
        if (m_StoredState == eReadyIdle)
            m_StoredState = eIdle;

        const eStates current = m_CurrentState;
        const eStates stored = m_StoredState;
        if (current != eDEAD || stored == eDEAD)
        {
            if (m_NextState != eInvestigate
                || (current != eInvestigate_StandDown_Animate
                    && current != eInvestigate_StandDown_Timer))
            {
                if (current != stored)
                    m_NextState = stored;
            }
        }
        m_StoredState = eNULL;
    }

    bool CellGuard::CanReact() const
    {
        switch (m_CurrentState)
        {
        case eNULL:
        case eSetupState:
        case eRespawning:
        case eRespawn_Wander:
        case eVehicleDriver:
        case eVehiclePassenger:
        case eVehicleStopping:
        case eVehicleExitting:
        case eRappelling:
        case eReacting:
        case eDEAD:
            return false;
        default:
            return true;
        }
    }

    void CellGuard::SubscribeNotifications()
    {
        m_pSubscribe6 = SubscribeImmediate(6, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pSubscribe3B = SubscribeImmediate(0x3B, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pSubscribe3A = SubscribeImmediate(0x3A, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pSubscribe37 = SubscribeImmediate(0x37, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pSubscribe2C = SubscribeImmediate(0x2C, m_pHost, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
    }

    void CellGuard::UnsubscribeNotifications()
    {
        if (m_pSubscribe6)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscribe6);
            m_pSubscribe6 = 0;
        }
        if (m_pSubscribe3B)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscribe3B);
            m_pSubscribe3B = 0;
        }
        if (m_pSubscribe3A)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscribe3A);
            m_pSubscribe3A = 0;
        }
        if (m_pSubscribe37)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscribe37);
            m_pSubscribe37 = 0;
        }
        if (m_pSubscribe2C)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pSubscribe2C);
            m_pSubscribe2C = 0;
        }
    }

    void CellGuard::OnExit()
    {
        UnsubscribeNotifications();
        m_bReactResupplyPointSet = false;
        if (m_pEffectInstance)
        {
            m_pEffectInstance->StopEmitters();
            m_pEffectInstance->SetAsOrphan();
            m_pEffectInstance->Release();
            m_pEffectInstance = 0;
        }
        m_pLastNode = 0;
        m_CurrentState = eDEAD;
        m_NextState = eDEAD;
    }

    void CellGuard::OnAttacked(CHARACTER::cCharacter *pAttacker, const Fun_Runtime::Vec3 &vPosition, cAIEvent *)
    {
        const bool bDead = m_NextState == eDEAD || m_CurrentState == eDEAD;
        if (bDead)
            return;

        SetTargetAndEnemy(pAttacker, vPosition, true);
        if (CanReact())
        {
            if (m_CurrentState != eDEAD
                && (m_NextState != eInvestigate
                    || (m_CurrentState != eInvestigate_StandDown_Animate
                        && m_CurrentState != eInvestigate_StandDown_Timer))
                && m_CurrentState != eMoveToCover)
            {
                m_NextState = eMoveToCover;
            }
        }
    }
}
