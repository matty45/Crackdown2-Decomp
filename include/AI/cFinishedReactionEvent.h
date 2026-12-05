// AI::cFinishedReactionEvent (Crackdown 2): STAND-IN; the class name is ours.
// CD2's event type 3 is registered as "AIE_FINISHED_REACTION" (initializer 0x82F779D8, registration object
// 0x8381749C, table 0x820FDF6C with RetScriptTypeRegistration 0x8241AE88). Its constructor 0x8241C380 chains to
// cAIEvent (size 0x44) and stores a source object ID at +0x44 and a success byte at +0x48.
#ifndef AI_CFINISHEDREACTIONEVENT_H
#define AI_CFINISHEDREACTIONEVENT_H

#include "AI/cAIEvent.h"
#include "cd2/layout.h"

namespace AI
{
    class cFinishedReactionEvent : public cAIEvent
    {
    public:
        unsigned int m_nSourceObjectID; // 0x44
        bool m_bSuccess;                // 0x48

        CD2_LAYOUT_CHECKS(cFinishedReactionEvent,
            CD2_SIZE(cFinishedReactionEvent, 0x4C)
            CD2_OFFSET(cFinishedReactionEvent, m_nSourceObjectID, 0x44)
            CD2_OFFSET(cFinishedReactionEvent, m_bSuccess, 0x48))
    };
}

#endif // AI_CFINISHEDREACTIONEVENT_H
