// AI::cAiTargetInfo (Crackdown 2): STAND-IN for two flags only. RuffKing names. Evidence:
//   - The script methods "IsPrimaryFireBlocked" and "IsTargetVisible" (registered by 0x822572C8, next to the
//     "eTargetEventFlags" enum) are 0x823E7C30 (returns the byte at 0x20) and 0x823E7C38 (the byte at 0x2E). RuffKing's
//     cAiTargetInfo has m_bPrimaryFireBlocked at 0x8 and m_bVisible at 0x16: 0xE apart, as here.
//   - Both copies lie in cAiPlayer.cpp's range: the linker folded identical getters and kept the copies from
//     cAiPlayer's object, so src/AI/cAiPlayer.cpp defines them.
#ifndef AI_CAITARGETINFO_H
#define AI_CAITARGETINFO_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/scripthost.h"

namespace AI
{
    // Base cScriptHost: CD2 pushes RetTargetInfo's result to Lua as a script host without adjusting the pointer (the
    // invoke 0x8254FBC0), and the first field after the base's 0x1C bytes is RuffKing's first flag.
    class cAiTargetInfo : public Fun_Runtime::cScriptHost
    {
    public:
        // RuffKing field name; CD2 registers the getter at 0x8244D9A0 under this name.
        bool m_bPrimaryFireInRange;             // 0x1C
        // RuffKing's primary-fire flags; CD2's block starts 0x18 after RuffKing's, as the getter-based shift
        // (m_bPrimaryFireBlocked 0x8 -> 0x20) shows. CellMinigun::OnDetectedEnemy (0x824C3510) reads these in place
        // (0x1D, 0x1F, 0x1E, 0x20), so they are public as its direct access requires.
        bool m_bPrimaryFireTooClose;            // 0x1D
        bool m_bPrimaryFireAreaClear;           // 0x1E
        bool m_bPrimaryFirePathClear;           // 0x1F
        bool m_bPrimaryFireBlocked;             // 0x20
    private:
        unsigned char m_pad21[0x2E - 0x21];
    public:
        // Public: Reaper::HasLoSToTarget (0x824B6010) reads 0x2F and 0x2E in place.
        bool m_bVisible;                        // 0x2E
        // RuffKing's m_bFacingTarget (its +0x17; CD2's bytes are 0x18 after RuffKing's m_bVisible as well).
        bool m_bFacingTarget;                   // 0x2F
    private:
        unsigned char m_pad30[0x37 - 0x30];
    protected:
        // RuffKing's names and order (its +0x1E/+0x1F). CellMinigun::OnAttacking (0x824C3BB8) tests 0x38 before 0x37,
        // as RuffKing's tests m_bIsDeleted before m_bIsAlive.
        bool m_bIsAlive;                        // 0x37
        bool m_bIsDeleted;                      // 0x38
    private:
        unsigned char m_pad39[0x4C - 0x39];
    public:
        // RuffKing's name: FreakBase::On180TurnFinished (0x824AD9D8) compares it with fSTART_CHASING_DP (0.866), as
        // RuffKing's does, and reads it in place.
        float m_fLastFacingTargetDP;            // 0x4C

    public:
        // CD2 0x8244DCD8 builds the cClass "cAiTargetInfo"; cAiTargetPositionInfo's inheritance registrar
        // (0x82F82898) calls it for the parent.
        static Fun_Runtime::cClass &StaticCreateClass();
        // RuffKing's names; CD2 0x8234FD08 applies a flag word and 0x82450738 returns a squared 3-D distance.
        void SetFlags(unsigned int nFlags);
        float RetDistanceSq() const;
        bool IsPrimaryFireInRange() const;
        bool IsPrimaryFireBlocked() const;
        bool IsTargetVisible() const;
        // RuffKing's; CD2 0x82450418 (CellMinigun's OnAttacking/OnInvestigating pass the suppress duration).
        bool CanPrimaryFire(float fSuppressingFireTime) const;
        // RuffKing's accessors; CD2's behaviours read the bytes in place.
        bool IsTargetAlive() const { return m_bIsAlive; }
        bool IsTargetDeleted() const { return m_bIsDeleted; }
        bool IsFacingTarget() const { return m_bFacingTarget; }

        CD2_LAYOUT_CHECKS(cAiTargetInfo,
            CD2_OFFSET(cAiTargetInfo, m_bPrimaryFireInRange, 0x1C)
            CD2_OFFSET(cAiTargetInfo, m_bPrimaryFireTooClose, 0x1D)
            CD2_OFFSET(cAiTargetInfo, m_bPrimaryFireAreaClear, 0x1E)
            CD2_OFFSET(cAiTargetInfo, m_bPrimaryFirePathClear, 0x1F)
            CD2_OFFSET(cAiTargetInfo, m_bPrimaryFireBlocked, 0x20)
            CD2_OFFSET(cAiTargetInfo, m_bVisible, 0x2E)
            CD2_OFFSET(cAiTargetInfo, m_bFacingTarget, 0x2F)
            CD2_OFFSET(cAiTargetInfo, m_bIsAlive, 0x37)
            CD2_OFFSET(cAiTargetInfo, m_bIsDeleted, 0x38)
            CD2_OFFSET(cAiTargetInfo, m_fLastFacingTargetDP, 0x4C))
    };
}

#endif // AI_CAITARGETINFO_H
