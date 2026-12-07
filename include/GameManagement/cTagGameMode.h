// GameManagement::cTagGameMode (Crackdown 2): STAND-IN. Only the non-virtual method cTagParticipant's Term
// (0x82853BC0) calls is declared; RuffKing's class has this signature and CD2 0x82852958 reads its orb-carrier
// list at +0x30. Its body stays in cTagGameMode.cpp's own (unscaffolded) range.
#ifndef GAMEMANAGEMENT_CTAGGAMEMODE_H
#define GAMEMANAGEMENT_CTAGGAMEMODE_H

#include "GameManagement/cGameMode.h"

namespace PLAYER { class cPlayer; }

namespace GameManagement
{
    class cTagParticipant;

    class cTagGameMode : public cGameMode
    {
    public:
        void RemoveOrbCarrier(cTagParticipant *pTagParticipant, PLAYER::cPlayer *pPlayer);
    };
}

#endif
