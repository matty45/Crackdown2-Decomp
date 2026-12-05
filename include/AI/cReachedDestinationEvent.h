// AI::cReachedDestinationEvent (Crackdown 2): STAND-IN; the class name is ours.
// CD2's event type 2 is registered as "AIE_REACHED_DESTINATION" (initializer 0x82F77980, registration object
// 0x83817478, table 0x820FCFCC with RetScriptTypeRegistration 0x82407B20). Its constructor 0x82407AA8 chains to
// cAIEvent (size 0x44) and then stores a source object ID at +0x44 and a success byte at +0x48.
#ifndef AI_CREACHEDDESTINATIONEVENT_H
#define AI_CREACHEDDESTINATIONEVENT_H

#include "AI/cAIEvent.h"
#include "cd2/layout.h"

namespace AI
{
    class cReachedDestinationEvent : public cAIEvent
    {
    public:
        unsigned int m_nSourceObjectID; // 0x44
        bool m_bSuccess;                // 0x48

        CD2_LAYOUT_CHECKS(cReachedDestinationEvent,
            CD2_SIZE(cReachedDestinationEvent, 0x4C)
            CD2_OFFSET(cReachedDestinationEvent, m_nSourceObjectID, 0x44)
            CD2_OFFSET(cReachedDestinationEvent, m_bSuccess, 0x48))
    };
}

#endif // AI_CREACHEDDESTINATIONEVENT_H
