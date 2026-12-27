// src/ExplosionManager/cExplosionManager.cpp
//
// Class: cExplosionManager (namespace: ExplosionManager). Set up automatically: no function is matched yet. The address
// range and the evidence for it are in config/splits.txt; RuffKing's object for it is cExplosionManager.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/ExplosionManager/cExplosionManager.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/ExplosionManager/cExplosionManager.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "ExplosionManager/cExplosionManager.h"
#include "rws/classfactory.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "ExplosionManager/tExplosionData.h"
#include "ExplosionManager/cExplosionEffect.h"
#include "ExplosionManager/cExplosive.h"
#include "CHARACTER/cCharacterInterface.h"
#include "PLAYER/cPlayer.h"
#include "Trigger/cTriggerManager.h"

namespace ExplosionManager
{
    const Fun_Runtime::cClass &cExplosionManager::RetClass() const
    {
        return *ms_pcExplosionManagerClass;
    }

    bool cExplosionManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcExplosionManagerClass->IsA(c);
    }

    RWS::CAttributeHandler *cExplosionManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cExplosionManager();
    }

    const char *cExplosionManager::RetClassName() const
    {
        return "cExplosionManager";
    }

    // CD2 0x82FD5840 (initializer) and 0x8303FBD8 (at-exit destructor).
    Fun_Runtime::cClass &cExplosionManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cExplosionManagerClass = new Fun_Runtime::cClass(0x1ED8, "cExplosionManager", 0x928B0);
        return *cExplosionManagerClass;
    }

    void cExplosionManager::InitiateExplosion(tExplosionData &Data)
    {
        bool bChain = (Data.m_word78 & 2) != 0;
        cExplosionEffect *pExplosion;
        if (!Data.bHEExplosion && (Data.m_word78 & 1))
            pExplosion = Accumulate(Data);
        else
            pExplosion = CreateExplosionInstance(Data);

        if (pExplosion)
        {
            if (bChain)
                Chain(pExplosion, Data);
            pExplosion->StartExplosion();
        }

        if (Data.nChainLength > 1 && Data.pAttacker &&
            Data.pAttacker->RetCharacter() == PLAYER::RetLocalPlayerCharacter())
        {
            Trigger::cTriggerManager::Instance().NotifyEvent(Trigger::eTriggerEvent_ChainReaction);
        }
    }

    void cExplosionManager::GetExplosive(cExplosive **pExplosive)
    {
        *pExplosive = m_ExplosivePool.GetOne();
        if (*pExplosive)
            m_lpExplosive.push_back(*pExplosive);
    }

    void cExplosionManager::ReturnExplosive(cExplosive **pExplosive)
    {
        if (!pExplosive)
            return;

        cExplosive *p = *pExplosive;
        if (!p)
            return;

        Fun_Runtime::cListNode *pNode = m_lpExplosive.begin();
        Fun_Runtime::cListNode *pEnd = m_lpExplosive.end();
        while (pNode != pEnd)
        {
            if (pNode->m_pValue == p)
                break;
            pNode = pNode->m_pNext;
        }

        m_ExplosivePool.Free(p);
        pNode->m_pValue = 0;
        *pExplosive = 0;
    }

    const Fun_Runtime::cClass *cExplosionManager::ms_pcExplosionManagerClass = &cExplosionManager::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cExplosionManagercNonGameBaseInheritRegistrar(
        cExplosionManager::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cExplosionManagerRegistrar(
        "cExplosionManager", cExplosionManager::MakeNew, 0x928B0, false);
}
