// AI::cCloseAttackAgent (Crackdown 2): STAND-IN; not in the reference builds. CD2's constructor 0x82408DD8 (out of
// line) builds a cMoveAndFaceAgent (0x822333C0), installs table 0x820FD170 (RetAgentName 0x82408D18 returns
// "CloseAttackAgent"; slot 14, RetAgentClassID, is 0x82408CD0) and its members (animation parameters from 0xB4, whose
// IDs, times and flags the "SetCloseAttack...Anim" script methods set, and safe pointers); CreateAgent<cCloseAttackAgent>
// (0x823F9838) allocates 0x1C0 bytes. Only the time the "CloseAttack" script method (0x823F3C68) sets is modelled
// (name ours; Think, slot 5 at 0x82409220, counts it down). Its table has its own deleting destructor (0x82409000) and
// overrides ReInit, Think, OnEnter, OnExit, EventTrigger, EventAnimation (slots 4..9) and OnArrived (17).
#ifndef AI_CCLOSEATTACKAGENT_H
#define AI_CCLOSEATTACKAGENT_H

#include "AI/cMoveAndFaceAgent.h"

namespace AI
{
    class cCloseAttackAgent : public cMoveAndFaceAgent
    {
    public:
        cCloseAttackAgent(cCharacterBrain *pBrain);
        virtual ~cCloseAttackAgent();
        // RuffKing's pattern: the type's ID, allocated on first use (CD2 expands it into CreateAgent).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        virtual unsigned short RetAgentClassID();
        void SetCloseAttackTime(float fTime) { m_fCloseAttackTime = fTime; }

    public:
        // CD2's "SetCloseAttack...Anim" script methods (0x823F3CB8..0x823F3EC8) write one 0x14-byte record each at
        // 0xD0/0x100/0x130/0x160 and two floats in the arrays at 0x174/0x184. The flag bits keep the reference
        // cAnimationParams' order; bit 7 is unnamed (its assignment only clears the unused top bit).
        struct tAttackAnim
        {
            unsigned char m_pad00[0x1C];
            int m_nAnimID;                                      // 0x1C
            unsigned char m_pad20[4];
            float m_fPlayBackRate;                              // 0x24
            float m_fBlendInTime;                               // 0x28
            // The XDK allocates the first declared bitfield at bit 7 (big-endian), so this order yields the
            // reference's bit positions: PermitControl bit0, Sync bit1, BlendOut bit2, HoldAnimEnd bit3,
            // BlockInterrupts bit4, PlayAfterInteruption bit5, Loop bit6.
            unsigned char m_bBit7 : 1;                          // bit 7; name ours, no reference field
            unsigned char m_bLoop : 1;                          // bit 6
            unsigned char m_bPlayAfterInteruption : 1;          // bit 5
            unsigned char m_bBlockInterrupts : 1;               // bit 4
            unsigned char m_bHoldAnimEnd : 1;                   // bit 3
            unsigned char m_bBlendOut : 1;                      // bit 2
            unsigned char m_bSync : 1;                          // bit 1
            unsigned char m_bPermitControl : 1;                 // bit 0
            unsigned char m_pad2D[3];
            // One setter per flag, as the reference cAnimationParams; CD2's wrappers inline them, and each inlined
            // body leaves its own read-modify-write store (they are not merged into one).
            void SetSync(bool b) { m_bSync = b; }
            void SetHoldAnimEnd(bool b) { m_bHoldAnimEnd = b; }
            void SetBlockInterrupts(bool b) { m_bBlockInterrupts = b; }
            void SetPlayAfterInteruption(bool b) { m_bPlayAfterInteruption = b; }
            void SetBit7(bool b) { m_bBit7 = b; }
            CD2_LAYOUT_CHECKS(tAttackAnim,
                CD2_SIZE(tAttackAnim, 0x30)
                CD2_OFFSET(tAttackAnim, m_nAnimID, 0x1C)
                CD2_OFFSET(tAttackAnim, m_fPlayBackRate, 0x24)
                CD2_OFFSET(tAttackAnim, m_fBlendInTime, 0x28))
        };

        // Public: CD2's script wrappers in cCharacterEntityIF.cpp write these when they create the agent (the class
        // is not in the reference builds, so its real access is not recovered).
        unsigned char m_unmodelledB0[0xB4 - 0xB0];
        tAttackAnim m_standingAttack1;                          // 0xB4
        tAttackAnim m_standingAttack2;                          // 0xE4
        tAttackAnim m_runningAnimations;                        // 0x114
        tAttackAnim m_stompAnimations;                          // 0x144
        float m_afStandingAttackDistances[4];                   // 0x174
        float m_afStandingAttackTimes[4];                       // 0x184
        float m_fCloseAttackTime;                               // 0x194
        unsigned char m_unmodelled198[0x1C0 - 0x198];

        CD2_LAYOUT_CHECKS(cCloseAttackAgent,
            CD2_SIZE(cCloseAttackAgent, 0x1C0)
            CD2_OFFSET(cCloseAttackAgent, m_standingAttack1, 0xB4)
            CD2_OFFSET(cCloseAttackAgent, m_standingAttack2, 0xE4)
            CD2_OFFSET(cCloseAttackAgent, m_runningAnimations, 0x114)
            CD2_OFFSET(cCloseAttackAgent, m_stompAnimations, 0x144)
            CD2_OFFSET(cCloseAttackAgent, m_afStandingAttackDistances, 0x174)
            CD2_OFFSET(cCloseAttackAgent, m_afStandingAttackTimes, 0x184)
            CD2_OFFSET(cCloseAttackAgent, m_fCloseAttackTime, 0x194))
    };
}

#endif // AI_CCLOSEATTACKAGENT_H
