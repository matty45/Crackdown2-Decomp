// AI::cHeliAlignForPickupAgent (Crackdown 2): STAND-IN. RuffKing's cHeliAlignForPickupAgent : cAgent
// (AI/Agents/VehicleAgents/cHeliAlignForPickupAgent.h) with its fields 8 bytes later, after CD2's 0x10-byte cAgent, and
// without its two flags: CreateAgent<cHeliAlignForPickupAgent> (0x823F65B8) allocates 0x2C bytes and expands the
// constructor, which stores table 0x820FE6C8 (RetAgentName 0x821FF148 returns "cHeliAlignForPickupAgent"; slot 14,
// RetAgentClassID, is 0x8236E9A8), clears the target (0x10) and sets the offset and the two tolerances
// (0.0, 0.2 and 0.1). Its table has its own deleting destructor (0x82424DA8) and overrides Think (slot 5, 0x82424FC8)
// and OnEnter (6, 0x82424E40).
#ifndef AI_CHELIALIGNFORPICKUPAGENT_H
#define AI_CHELIALIGNFORPICKUPAGENT_H

#include "AI/cAgent.h"
#include "PHYSICS/cDynamicBody.h"
#include "fun_runtime/safedeletablepointer.h"

namespace AI
{
    class cCharacterEntityIF;

    class cHeliAlignForPickupAgent : public cAgent
    {
    public:
        cHeliAlignForPickupAgent(cCharacterBrain *pBrain)
            : cAgent(pBrain), m_fAlignmentVerticalOffset(0.0f), m_fArrivalDistanceTolerance(0.2f),
              m_fArrivalAngularTolerance(0.1f)
        {
        }
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        virtual void Think();
        virtual void OnEnter();
        virtual unsigned short RetAgentClassID();
        // RuffKing's (inline, an out-of-line copy at its 0x8234D030); CD2's copy is 0x823ECBF0. The object goes in
        // through a temporary safe pointer.
        void SetTarget(PHYSICS::cDynamicBody *pDB) { m_pTarget = pDB; }
        // Burn's inline.
        void SetAlignmentVerticalOffset(float fVOffset) { m_fAlignmentVerticalOffset = fVOffset; }
        // RuffKing's (0x8234DBF8), which also takes the vertical offset; CD2's (0x823F1EB8, in cCharacterEntityIF's
        // object) sets it to zero itself.
        static void ActivateAgent(cCharacterEntityIF *pNPC, PHYSICS::cDynamicBody *pTarget);

    private:
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cDynamicBody> m_pTarget;    // 0x10
        float m_fAlignmentVerticalOffset;                                       // 0x20
        float m_fArrivalDistanceTolerance;                                      // 0x24
        float m_fArrivalAngularTolerance;                                       // 0x28

        CD2_LAYOUT_CHECKS(cHeliAlignForPickupAgent,
            CD2_SIZE(cHeliAlignForPickupAgent, 0x2C)
            CD2_OFFSET(cHeliAlignForPickupAgent, m_pTarget, 0x10)
            CD2_OFFSET(cHeliAlignForPickupAgent, m_fAlignmentVerticalOffset, 0x20)
            CD2_OFFSET(cHeliAlignForPickupAgent, m_fArrivalDistanceTolerance, 0x24)
            CD2_OFFSET(cHeliAlignForPickupAgent, m_fArrivalAngularTolerance, 0x28))
    };
}

#endif // AI_CHELIALIGNFORPICKUPAGENT_H
