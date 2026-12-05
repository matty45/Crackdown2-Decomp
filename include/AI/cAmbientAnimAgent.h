// AI::cAmbientAnimAgent (Crackdown 2): STAND-IN. Layout and names from RuffKing/Burn
// (AI/Agents/cAmbientAnimAgent.h); CD2's CreateAgent<cAmbientAnimAgent> (0x823F8530) allocates 0xC0 bytes and its
// constructor writes m_nAnimFlags at 0xAC, which cCharacterEntityIF::ActivateAmbientAnimAgent sets to 0x50 before
// activating the agent. The reference builds' cAgent has 14 slots; CD2's has 15, so SetAnimParams (RuffKing's slot at
// vtable offset 56) is slot 15 here and CD2's cCharacterEntityIF call reads vtable offset 0x3C.
#ifndef AI_CAMBIENTANIMAGENT_H
#define AI_CAMBIENTANIMAGENT_H

#include "AI/cAgent.h"
#include "fun_runtime/randgen.h"
#include "fun_runtime/vectorip.h"

namespace AI
{
    class cAnimParams;

    class cAmbientAnimAgent : public cAgent
    {
    public:
        cAmbientAnimAgent(cCharacterBrain *pBrain) : cAgent(pBrain) {}
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        virtual void SetAnimParams(const Fun_Runtime::cVectorip<cAnimParams *, 10> &aParams);
        void SetFlags(unsigned short nFlags) { m_nAnimFlags = nFlags; }
        virtual unsigned short RetAgentClassID();

    private:
        unsigned char m_unmodelled10[0x50 - 0x10];
        Fun_Runtime::cRandGen m_RandomGenerator;                         // 0x50
        unsigned char m_unmodelled58[0x60 - 0x58];
        Fun_Runtime::cVectorip<cAnimParams *, 10> m_AnimParamList;       // 0x60
        float m_fInteruptTime;                                           // 0xA0
        float m_fInterruptTimer;                                         // 0xA4
        float m_fRate;                                                   // 0xA8
        unsigned short m_nAnimFlags;                                     // 0xAC
        unsigned char m_nCurrentAnim;                                    // 0xAE
        char m_nCurrentLoopCount;                                        // 0xAF
        char m_nMaxLoopCount;                                            // 0xB0
        unsigned char m_unmodelledB1[0xC0 - 0xB1];

        CD2_LAYOUT_CHECKS(cAmbientAnimAgent,
            CD2_SIZE(cAmbientAnimAgent, 0xC0)
            CD2_OFFSET(cAmbientAnimAgent, m_RandomGenerator, 0x50)
            CD2_OFFSET(cAmbientAnimAgent, m_AnimParamList, 0x60)
            CD2_OFFSET(cAmbientAnimAgent, m_fInteruptTime, 0xA0)
            CD2_OFFSET(cAmbientAnimAgent, m_nAnimFlags, 0xAC))
    };
}

#endif // AI_CAMBIENTANIMAGENT_H
