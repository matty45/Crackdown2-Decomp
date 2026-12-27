// AI::cCoverAgent (Crackdown 2): STAND-IN for its RetAgentClassID only. RuffKing's cCoverAgent :
// cFaceAndPrimaryFireAgent (AI/Agents/cCoverAgent.h) with its fields 0x10 bytes later, after CD2's 0x60-byte
// cFaceAndPrimaryFireAgent (RuffKing's m_nCoverAction 0x50 is CD2's 0x60, m_nMinGrenade 0x70 is 0x80, m_bValidCover
// 0x80 is 0x90). CD2's CreateAgent<cCoverAgent> (0x823F92A0) allocates 0xA0 bytes and installs table 0x82003EF0, whose
// RetAgentName (slot 1, 0x8240A800) returns "CoverAgent" and whose slot 14 is 0x823ECA48, this class's
// RetAgentClassID. The class overrides slots 15..17 (RuffKing's ShowDebugInfo, RetLostTarget/SetCoverPoint order is not
// settled here), so they stay undeclared: the table is not emitted by this file.
#ifndef AI_CCOVERAGENT_H
#define AI_CCOVERAGENT_H

#include "AI/cCoverPoint.h"
#include "AI/cFaceAndPrimaryFireAgent.h"

namespace AI
{
    class cCharacterEntityIF;

    // The table is not modelled (its overrides live in other objects), so the class must not emit a vftable into this
    // object; the CreateAgent instantiation that SetCoverAttributes calls is not matched (docs/matching-notes.md,
    // "no vtable-emitting matches unless the class table is fully modelled"). The original is likely abstract here.
    class __declspec(novtable) cCoverAgent : public cFaceAndPrimaryFireAgent
    {
    public:
        cCoverAgent(cCharacterBrain *pBrain) : cFaceAndPrimaryFireAgent(pBrain) {}
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        // RuffKing's SetAttributes; CD2's EnterEngagingFromCover sets the four ranges in place (inline here).
        void SetAttributes(unsigned short nMinGrenade, unsigned short nMaxGrenade,
                           unsigned short nMinLookOut, unsigned short nMaxLookOut)
        {
            m_nMinGrenade = nMinGrenade;
            m_nMaxGrenade = nMaxGrenade;
            m_nMinLookOut = nMinLookOut;
            m_nMaxLookOut = nMaxLookOut;
        }
        // RuffKing's (out of line there); CD2 expands it in ActivateAgent: the old cover point is let go first.
        void SetCoverPoint(cCoverPoint *pCoverPoint)
        {
            if (m_pCoverPoint)
                m_pCoverPoint->Unlock();
            m_pCoverPoint = pCoverPoint;
        }
        // RuffKing's static; CD2 0x823F3B58 creates the agent, points it at the cover and activates it.
        static void ActivateAgent(cCharacterEntityIF *pNPC, cCoverPoint *pCoverPoint);
        // RuffKing's static; CD2 0x823F3B08 expands the same CreateAgent + attribute stores. The fields below are
        // RuffKing's, whose +0x10 adjustment after CD2's larger cFaceAndPrimaryFireAgent gives CD2's offsets (the
        // CreateAgent<cCoverAgent> constructor stores words at 0x60..0x7C, the four attributes at 0x80..0x86 and
        // the four bytes at 0x90..0x93).
        static void SetCoverAttributes(cCharacterEntityIF *pNPC, const unsigned short &nMinGrenade,
            const unsigned short &nMaxGrenade, const unsigned short &nMinLookOut, const unsigned short &nMaxLookOut);
        virtual unsigned short RetAgentClassID();

    private:
        int m_nCurrentAction;                       // 0x60
        cCoverPoint *m_pCoverPoint;                 // 0x64
        float m_fIdleTime;                          // 0x68
        float m_fIdleTimer;                         // 0x6C
        float m_fFireWithoutSeeingTime;             // 0x70
        float m_fFireWithoutSeeingTimer;            // 0x74
        float m_fVisibilityTimer;                   // 0x78
        float m_fCounter;                           // 0x7C
        unsigned short m_nMinGrenade;               // 0x80
        unsigned short m_nMaxGrenade;               // 0x82
        unsigned short m_nMinLookOut;               // 0x84
        unsigned short m_nMaxLookOut;               // 0x86
        unsigned short m_nGrenadeCount;             // 0x88
        unsigned short m_nLookOutCount;             // 0x8A
        unsigned short m_nGrenadeRandomValue;       // 0x8C
        unsigned short m_nLookOutRandomValue;       // 0x8E
        bool m_bValidCover;                         // 0x90
        bool m_bNeedsReload;                        // 0x91
        bool m_bCanTargetBeSeen;                    // 0x92
        bool m_bLostTarget;                         // 0x93
        // CreateAgent<cCoverAgent> (0x823F92A0) allocates 0xA0 bytes; the tail is not modelled.
        unsigned char m_pad94[0xA0 - 0x94];

        CD2_LAYOUT_CHECKS(cCoverAgent,
            CD2_SIZE(cCoverAgent, 0xA0)
            CD2_OFFSET(cCoverAgent, m_nCurrentAction, 0x60)
            CD2_OFFSET(cCoverAgent, m_pCoverPoint, 0x64)
            CD2_OFFSET(cCoverAgent, m_nMinGrenade, 0x80)
            CD2_OFFSET(cCoverAgent, m_nMaxGrenade, 0x82)
            CD2_OFFSET(cCoverAgent, m_nMinLookOut, 0x84)
            CD2_OFFSET(cCoverAgent, m_nMaxLookOut, 0x86)
            CD2_OFFSET(cCoverAgent, m_bValidCover, 0x90))
    };
}

#endif // AI_CCOVERAGENT_H
