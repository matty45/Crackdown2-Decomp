// AI::cInvestigateAgent (Crackdown 2): STAND-IN for its RetAgentClassID only. RuffKing's cInvestigateAgent :
// cMoveAgent (AI/Agents/cInvestigateAgent.h); CD2's table 0x820FD618 is cMoveAgent's 21 slots with the overrides the
// reference names, its slot 14 being 0x823ECA90. CreateAgent<cInvestigateAgent> (0x823F67C8) installs that table.
#ifndef AI_CINVESTIGATEAGENT_H
#define AI_CINVESTIGATEAGENT_H

#include "AI/cMoveAgent.h"

namespace AI
{
    class cInvestigateAgent : public cMoveAgent
    {
    public:
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual unsigned short RetAgentClassID();
    };
}

#endif // AI_CINVESTIGATEAGENT_H
