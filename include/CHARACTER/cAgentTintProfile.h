#ifndef CHARACTER_cAgentTintProfile_H
#define CHARACTER_cAgentTintProfile_H

#include <xtl.h>
#include <xnamath.h>
#include "rws/attributes.h"
#include "cd2/layout.h"

namespace CHARACTER
{
    // RuffKing's enum; CD2's shared palette (0x830C15C8) has the same nine entries.
    enum eAgentTint
    {
        AT_DEFAULT = 0,
        AT_TEAM1,
        AT_TEAM2,
        AT_TEAM3,
        AT_TEAM4,
        AT_ORB_CARRIER,
        AT_PLAYERTAG_HUD,
        AT_GAMERTAG1_HUD,
        AT_GAMERTAG2_HUD,
        AT_NUM,
    };

    class cAgentTintProfile : public RWS::CAttributeHandler
    {
    private:
        static _XMCOLOR ms_anPalette[9];
    public:
        // RuffKing's inline accessor; CD2 reads the palette entry directly (e.g. cTagParticipant::CalcTintColour).
        static _XMCOLOR RetTintColour(eAgentTint nTint) { return ms_anPalette[nTint]; }
        virtual const char *RetClassName() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2: cAgentTintProfile's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x8255DD30
    };
}

#endif
