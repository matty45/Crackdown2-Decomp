// CHARACTER::eReaperJumpType (Crackdown 2): the jump kinds Reaper::JumpToPoint selects. Names and values from
// RuffKing/Burn's cActionDataReaperJump.h; CD2's TryJumpBomb (0x824B6118) and TryJumpSlash (0x824B6048) pass 2 and 3.
// The cActionDataReaperJump class itself is not modelled yet, so this header carries only the enum.
#ifndef CHARACTER_CACTIONDATAREAPERJUMP_H
#define CHARACTER_CACTIONDATAREAPERJUMP_H

namespace CHARACTER
{
    enum eReaperJumpType
    {
        eReaperJump_Navigation = 0,
        eReaperJump_WindowBurst,
        eReaperJump_Bomb,
        eReaperJump_Slash,
        eReaperJump_PropAttack,
    };
}

#endif
