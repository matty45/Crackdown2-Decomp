// AI::cAIEventSubscription (Crackdown 2): one script host's subscription to an event type. RuffKing names the class
// (AI/Event/cAIEventSubscription.h) and its subscriber, source filter, event type and user data. CD2's constructor
// (0x8243FFD0) differs: the subscriber is a safe pointer to a script host at 0xC, there is no handler list item, and the
// ID (0x34), which it takes from a counter, and the pointer at 0x38 follow the user data. cAIEvent's script method
// "RetID" (0x8243D618) returns the ID through the event's subscription; SubscribeImmediate's worker (0x8243FD18) links
// the subscriptions it makes for derived event types through 0x38. The last two names are ours.
#ifndef AI_CAIEVENTSUBSCRIPTION_H
#define AI_CAIEVENTSUBSCRIPTION_H

#include "fun_runtime/scripthost.h"
#include "fun_runtime/linkedlistitem.h"
#include "fun_runtime/safedeletablepointer.h"
#include "cd2/layout.h"

namespace AI
{
    class cAIEventSubscription : public Fun_Runtime::cLinkedListItem
    {
    public:
        cAIEventSubscription(Fun_Runtime::cScriptHost *pSubscriber, Fun_Runtime::cScriptHost *pSourceFilter,
            unsigned int eEventType, unsigned int nUserData);

    private:
        Fun_Runtime::cSafeDeletablePointer<Fun_Runtime::cScriptHost> m_pSubscriber;   // 0xC
        Fun_Runtime::cSafeDeletablePointer<Fun_Runtime::cScriptHost> m_pSourceFilter; // 0x1C
        unsigned int m_eEventType;                                                    // 0x2C
        unsigned int m_nUserData;                                                     // 0x30
        unsigned int m_nID;                                                           // 0x34
        cAIEventSubscription *m_pLinkedSubscription;                                  // 0x38

        CD2_LAYOUT_CHECKS(cAIEventSubscription,
            CD2_SIZE(cAIEventSubscription, 0x3C)
            CD2_OFFSET(cAIEventSubscription, m_pSubscriber, 0xC)
            CD2_OFFSET(cAIEventSubscription, m_pSourceFilter, 0x1C)
            CD2_OFFSET(cAIEventSubscription, m_eEventType, 0x2C)
            CD2_OFFSET(cAIEventSubscription, m_nUserData, 0x30)
            CD2_OFFSET(cAIEventSubscription, m_nID, 0x34)
            CD2_OFFSET(cAIEventSubscription, m_pLinkedSubscription, 0x38))
    };
}

#endif // AI_CAIEVENTSUBSCRIPTION_H
