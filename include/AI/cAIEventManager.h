// AI::cAIEventManager (Crackdown 2): STAND-IN for the AI event singleton. RuffKing's class (AI/Event/cAIEventManager.h)
// keeps its instance in ms_pEventManager, and RuffKing's inline cAIEventHandler::Unsubscribe forwards the subscription
// to the instance's Unsubscribe. CD2's behaviours do not derive from cAIEventHandler (NPCBehaviour's m_pHost follows
// cNonGameBase at 0x7C); they load the instance from 0x83800988 and call Unsubscribe (0x8243F860) with their
// subscription themselves, as CellTurret::OnExit (0x824C5648) does.
// CD2's camera code (0x82536C50) reads the queue size at +0x50 and allocates events from the shared
// cSmallBlockAllocator at 0x83818564 through the inlined AllocEventBlock.
#ifndef AI_CAIEVENTMANAGER_H
#define AI_CAIEVENTMANAGER_H

#include "cd2/layout.h"
#include "AI/cSmallBlockAllocator.h"
#include "AI/cAIEventSubscription.h"
#include <new>

namespace AI
{
    class cAIEvent;

    class cAIEventManager
    {
    public:
        // CD2 0x8243F7B0: queues a subscription, which the next update adds.
        cAIEventSubscription *Subscribe(Fun_Runtime::cScriptHost *pSubscriber, unsigned int eAIEventType,
            Fun_Runtime::cScriptHost *pSourceFilter, unsigned int nUserData);
        // CD2 expands it in cScriptHost::SubscribeImmediate (0x8276F1B8): the subscription is added at once.
        cAIEventSubscription *SubscribeImmediate(Fun_Runtime::cScriptHost *pSubscriber, unsigned int eAIEventType,
            Fun_Runtime::cScriptHost *pSourceFilter, unsigned int nUserData)
        {
            cAIEventSubscription *pSubscription = static_cast<cAIEventSubscription *>(
                ms_SubscriptionAllocator.AllocSmallBlock(sizeof(cAIEventSubscription)));
            if (pSubscription)
                new (pSubscription) cAIEventSubscription(pSubscriber, pSourceFilter, eAIEventType, nUserData);
            AddSubscription(pSubscription);
            return pSubscription;
        }
        cAIEventSubscription *Unsubscribe(cAIEventSubscription *pSubscription);
        // CD2 0x82389508: appends an event to the manager's event list (RuffKing's AddEvent).
        void AddEvent(cAIEvent *pEvent);
        // RuffKing's inline accessor; CD2 0x82536C50 tests it against the 1500-event limit.
        unsigned int RetNumEvents() const { return m_nEventQueueSize; }
        // RuffKing's inline AllocEventBlock (CD2 0x824BA9E0) over the shared event allocator.
        void *AllocEventBlock(unsigned int nBlockSize) { return ms_EventAllocator.AllocSmallBlock(nBlockSize); }

        static cAIEventManager *ms_pEventManager;
        static cSmallBlockAllocator ms_SubscriptionAllocator; // CD2 0x83818548
        static cSmallBlockAllocator ms_EventAllocator;        // CD2 0x83818564

    private:
        // CD2 0x8243FD18: adds the subscription to its event type's list, and one more for each type derived from it.
        void AddSubscription(cAIEventSubscription *pSubscription);

        // Only the queue size CD2 reads is modelled; the rest of RuffKing's layout differs in CD2.
        unsigned char m_unmodelled0[0x50];
        unsigned int m_nEventQueueSize; // 0x50
        CD2_LAYOUT_CHECKS(cAIEventManager,
            CD2_OFFSET(cAIEventManager, m_nEventQueueSize, 0x50))
    };
}

#endif // AI_CAIEVENTMANAGER_H
