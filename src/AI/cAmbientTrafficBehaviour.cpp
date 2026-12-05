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
#include "AI/cAmbientTrafficBehaviour.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "AI/BehaviourClassID.h"
#include "rws/msg.h"
#include "Sim/cTimeOfDay.h"
#include "AI/cAIEventManager.h"

namespace AI
{
    const Fun_Runtime::cClass *cAmbientTrafficBehaviour::ms_pcAmbientTrafficBehaviourClass = &cAmbientTrafficBehaviour::StaticCreateClass();

    cAmbientTrafficBehaviour::cAmbientTrafficBehaviour() {}

    const Fun_Runtime::cClass &cAmbientTrafficBehaviour::RetClass() const
    {
        return *ms_pcAmbientTrafficBehaviourClass;
    }

    const char *cAmbientTrafficBehaviour::RetClassName() const
    {
        return "cAmbientTrafficBehaviour";
    }

    bool cAmbientTrafficBehaviour::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAmbientTrafficBehaviourClass->IsA(c);
    }

    RWS::CAttributeHandler *cAmbientTrafficBehaviour::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAmbientTrafficBehaviour();
    }

    static RWS::CClassFactory::CRegistrar cAmbientTrafficBehaviourRegistrar(
        "cAmbientTrafficBehaviour", cAmbientTrafficBehaviour::MakeNew, 0x140, false);

    Fun_Runtime::cClass &cAmbientTrafficBehaviour::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAmbientTrafficBehaviourClass = new Fun_Runtime::cClass(g_nBehaviourClassID++, "cAmbientTrafficBehaviour", 0x140);
        return *cAmbientTrafficBehaviourClass;
    }

    // CD2 0x82F99898: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAmbientTrafficBehaviourNPCBehaviourInheritRegistrar(
        AI::cAmbientTrafficBehaviour::StaticCreateClass(), AI::NPCBehaviour::StaticCreateClass());

    // CD2 0x82F99950: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAmbientTrafficBehaviourSpawningRegistrar(
        cAmbientTrafficBehaviour::StaticCreateClass(), cAmbientTrafficBehaviour::SpawnFromPrototype);

    RWS::CAttributeHandler *cAmbientTrafficBehaviour::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cAmbientTrafficBehaviour;
        return 0;
    }

    void cAmbientTrafficBehaviour::HandleEvents(RWS::CMsg &pMsg)
    {
        if (pMsg.Id == iMsgTODDawn)
            m_bIsNight = false;
        if (pMsg.Id == iMsgTODDusk)
            m_bIsNight = true;
    }

    void cAmbientTrafficBehaviour::UnregisterEvents()
    {
        if (m_pUnknownE4)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknownE4);
            m_pUnknownE4 = 0;
        }
        if (m_pUnknownE8)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknownE8);
            m_pUnknownE8 = 0;
        }
        if (m_pUnknownEC)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknownEC);
            m_pUnknownEC = 0;
        }
        if (m_pUnknownF0)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknownF0);
            m_pUnknownF0 = 0;
        }
        if (m_pUnknown110)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown110);
            m_pUnknown110 = 0;
        }
        if (m_pUnknown114)
        {
            cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown114);
            m_pUnknown114 = 0;
        }
        if (m_pUnknown118)
            m_pUnknown118 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown118);
        UnLinkMsg(iMsgTODDawn);
        UnLinkMsg(iMsgTODDusk);
    }

    void cAmbientTrafficBehaviour::OnExit()
    {
        UnregisterEvents();
    }
}
