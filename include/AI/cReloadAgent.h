// AI::cReloadAgent (Crackdown 2): STAND-IN. CD2's CreateAgent<cReloadAgent> (0x823F58C0) allocates 0x50 bytes, builds
// a cFaceAgent and installs table 0x820FDF9C (RetAgentName 0x8241C6A8 returns "ReloadAgent"; slot 14,
// RetAgentClassID, is 0x8241C660). Its own fields are not modelled.
#ifndef AI_CRELOADAGENT_H
#define AI_CRELOADAGENT_H

#include "AI/cFaceAgent.h"

namespace AI
{
    class cReloadAgent : public cFaceAgent
    {
    public:
        cReloadAgent(cCharacterBrain *pBrain)
            : cFaceAgent(pBrain), m_bTriggered(false), m_fDelayTime(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0)
        {
        }
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        virtual unsigned short RetAgentClassID();

    private:
        // RuffKing's fields, whose +0x10 adjustment after CD2's larger cAgent gives 0x40/0x44 (the CD2 constructor
        // stores false and CONST_FLOAT_0 there).
        bool m_bTriggered;                          // 0x40
        float m_fDelayTime;                         // 0x44

        CD2_LAYOUT_CHECKS(cReloadAgent,
            CD2_SIZE(cReloadAgent, 0x50)
            CD2_OFFSET(cReloadAgent, m_bTriggered, 0x40)
            CD2_OFFSET(cReloadAgent, m_fDelayTime, 0x44))
    };
}

#endif // AI_CRELOADAGENT_H
