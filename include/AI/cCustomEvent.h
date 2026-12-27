// AI::cCustomEvent (Crackdown 2): the event cScriptHost's script method "NotifyCustomEvent" (0x8276F278) posts. The class
// name is ours, after its script type "AIE_CUSTOM" (registrar 0x83817674, initializer 0x82F77E98) as RuffKing's
// cDiedEvent is AIE_DIED. CD2 builds it in place: cAIEvent's constructor with event type 0x6C, the script's number at
// 0x44, and the table 0x82146F18, which overrides slots 1, 5 (0x8243E518 adds the number to the event's text) and 6
// (0x8243E2E0 compares it with the subscription's user data).
#ifndef AI_CCUSTOMEVENT_H
#define AI_CCUSTOMEVENT_H

#include "AI/cAIEvent.h"
#include "fun_runtime/script_type_registrar.h"
#include "cd2/layout.h"

namespace AI
{
    class cCustomEvent : public cAIEvent
    {
    public:
        cCustomEvent(Fun_Runtime::cScriptHost *pSource, unsigned int nCustomEvent)
            : cAIEvent(0x6C, pSource), m_nCustomEvent(nCustomEvent) {}
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        virtual Fun_Runtime::cString RetDebugString();
        virtual bool ApplyFilter(cAIEventSubscription &);

    protected:
        unsigned int m_nCustomEvent;

        CD2_LAYOUT_CHECKS(cCustomEvent,
            CD2_SIZE(cCustomEvent, 0x48)
            CD2_OFFSET(cCustomEvent, m_nCustomEvent, 0x44))
    };
}

// CD2 0x83817674 registers AIE_CUSTOM under AIEvent; the global's name is ours.
extern Fun_Runtime::cScriptTypeRegistrar<AI::cCustomEvent> g_cCustomEvent;

// CD2 emits it with the event's table, in cScriptHost's object (0x8276ED20).
inline const Fun_Runtime::cScriptTypeRegistration *AI::cCustomEvent::RetScriptTypeRegistration() const
{
    return &g_cCustomEvent;
}

#endif // AI_CCUSTOMEVENT_H
