// STAND-IN: GameManagement::cGameModeSession. The reference class derives from cReplicatedClass and
// Network::cNetRoleObject and holds its game mode at +0x24C (RuffKing cGameModeSession.h); CD2's cTagParticipant
// methods (0x82853BC0, 0x828545D0, 0x82854720) read that pointer at 0x24C, which this layout reproduces. The fields
// between the net-role base and it are not modelled yet.
#ifndef GAMEMANAGEMENT_CGAMEMODESESSION_H
#define GAMEMANAGEMENT_CGAMEMODESESSION_H

#include "network/cReplicatedClass.h"
#include "network/netrole.h"
#include "cd2/layout.h"

namespace GameManagement
{
    class cGameMode;
    class cGameModeArena;

    // RuffKing's enum; CD2's IsPlayingAMiniGame (0x82724928) compares the session's start method with 1.
    enum etGameModeStartMethod
    {
        eGMSM_FrontEnd = 0,
        eGMSM_MiniGame,
        eGMSM_Debug,
        eGMSM_Max,
    };

    class cGameModeSession : public cReplicatedClass, public Network::cNetRoleObject
    {
    public:
        unsigned char m_unknown238[0x24C - 0x238];
        cGameMode *m_pGameMode;                                 // 0x24C
        cGameModeArena *m_pArena;                               // 0x250
        etGameModeStartMethod m_eSessionStartMethod;            // 0x254
        unsigned char m_unmodelled258[0x2D0 - 0x258];
        // CD2 0x8252DB88 compares this against 3 before detaching the debug-camera body. Name ours.
        int m_word2D0;                                          // 0x2D0

        CD2_LAYOUT_CHECKS(cGameModeSession,
            CD2_OFFSET(cGameModeSession, m_pGameMode, 0x24C)
            CD2_OFFSET(cGameModeSession, m_pArena, 0x250)
            CD2_OFFSET(cGameModeSession, m_eSessionStartMethod, 0x254)
            CD2_OFFSET(cGameModeSession, m_word2D0, 0x2D0))
    };
}

#endif
