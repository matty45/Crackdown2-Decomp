// STAND-IN: GameManagement::cGameModeManager. The reference class (RuffKing cGameModeManager.h) derives from
// GDb::cDebugPageHandler, RWS::CEventHandler and SaveGame::cLoadSaveObject; none of those layouts is modelled here
// because CD2's code seen so far only calls RetCurrentGameModeSession, which reads the session list without a
// complete-object layout. The class is described as a stand-in for the rest of its layout.
// Evidence: CD2's IsPlayingAMiniGame (0x82724928) loads the manager pointer at 0x83801614 and calls
// RetCurrentGameModeSession at 0x822CA300 (33 instructions, 195 callers); RuffKing names both, and the session it
// returns holds m_eSessionStartMethod at +0x254.
#ifndef GAMEMANAGEMENT_CGAMEMODEMANAGER_H
#define GAMEMANAGEMENT_CGAMEMODEMANAGER_H

#include "GameManagement/cGameModeSession.h"

namespace GameManagement
{
    class cGameModeManager
    {
    public:
        cGameModeSession *RetCurrentGameModeSession() const;
    };

    // RuffKing's name; CD2 0x83801614. Declared once here (R2).
    extern cGameModeManager *g_pGameModeManager;

    // RuffKing's inline accessor; CD2's 0x82724928 loads the global directly rather than calling an out-of-line copy.
    inline cGameModeManager *RetGameModeManager()
    {
        return g_pGameModeManager;
    }
}

#endif // GAMEMANAGEMENT_CGAMEMODEMANAGER_H
