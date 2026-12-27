// AI::cChaseDrivingAgent (Crackdown 2): STAND-IN. RuffKing's cChaseDrivingAgent : cSimpleDrivingAvoidanceAgent
// (AI/Agents/VehicleAgents/cChaseDrivingAgent.h). CD2's constructor 0x82421148 (out of line) builds a
// cSimpleDrivingAvoidanceAgent (0x821D1880) and installs table 0x820FE570 (RetAgentName 0x82421138 returns
// "ChaseDrivingAgent"; slot 14, RetAgentClassID, is 0x824210F0) and the target's safe pointer at 0x5C;
// CreateAgent<cChaseDrivingAgent> (0x823F5ED8) allocates 0x1C0 bytes. CD2's path object is larger than RuffKing's (0xC0
// bytes, embedded points at 0x80 and vectors at 0x140/0x150), so only the members up to the arrival handler and the two
// flags after the path are declared. Its table has its own deleting destructor (0x82421288) and overrides Think, OnEnter
// and OnExit (slots 5..7) and slot 12.
#ifndef AI_CCHASEDRIVINGAGENT_H
#define AI_CCHASEDRIVINGAGENT_H

#include "AI/cSimpleDrivingAvoidanceAgent.h"
#include "gom/game_base.h"
#include "fun_runtime/safedeletablepointer.h"

namespace AI
{
    class cCharacterEntityIF;
    class cArrivalHandler;

    class cChaseDrivingAgent : public cSimpleDrivingAvoidanceAgent
    {
    public:
        cChaseDrivingAgent(cCharacterBrain *pBrain);
        virtual ~cChaseDrivingAgent();
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        virtual void Think();
        virtual void OnEnter();
        virtual void OnExit();
        virtual void vf12();
        virtual unsigned short RetAgentClassID();
        // RuffKing's (inline, an out-of-line copy at its 0x82348320); CD2's copy is 0x823ECAD8. The object goes in
        // through a temporary safe pointer.
        void SetTarget(cGameBase *pNGBObj) { m_pTarget = pNGBObj; }
        // Burn's inline.
        void SetFollowMode(bool bEnableFollowMode) { m_bFollowMode = bEnableFollowMode; }
        // RuffKing's ActivateAgent also takes the chase configuration and an arrival handler (CD2's copy of that one is
        // 0x823F13D8); this one (0x823F1538, one caller) sets the target and the follow mode. Both are in
        // cCharacterEntityIF's object. This overload is ours.
        static void ActivateAgent(cCharacterEntityIF *pNPC, cGameBase *pTarget);

    private:
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pTarget;    // 0x5C
        cArrivalHandler *m_pArrivalHandler;                         // 0x6C
        unsigned char m_unmodelled70[0x130 - 0x70];                 // RuffKing's m_Path
        bool m_bHaveHPath;                                          // 0x130
        bool m_bFollowMode;                                         // 0x131
        unsigned char m_unmodelled132[0x1C0 - 0x132];

        CD2_LAYOUT_CHECKS(cChaseDrivingAgent,
            CD2_SIZE(cChaseDrivingAgent, 0x1C0)
            CD2_OFFSET(cChaseDrivingAgent, m_pTarget, 0x5C)
            CD2_OFFSET(cChaseDrivingAgent, m_pArrivalHandler, 0x6C)
            CD2_OFFSET(cChaseDrivingAgent, m_bFollowMode, 0x131))
    };
}

#endif // AI_CCHASEDRIVINGAGENT_H
