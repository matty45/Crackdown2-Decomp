// src/Session/gamesession.cpp
//
// RuffKing's gamesession.obj (Libraries/Shared/Session/gamesession.cpp): the running session. Only the function that
// netcrackdown.cpp's session functions need in their link is here; config/splits.txt has the address range.

#include "Session/Session.h"
#include "Xenon/ConsoleInfo.h"

namespace Session
{
    bool IsSignedInGold()
    {
        switch (Xenon::RetUserState(RetUserID()))
        {
        case Xenon::eUserState_NotSignedIn:
        case Xenon::eUserState_SignedInLocal:
            return false;
        case Xenon::eUserState_SignedInOnline:
        case Xenon::eUserState_SignedInGuest:
            return false;
        case Xenon::eUserState_SignedInOnlineGold:
            return true;
        }
        return false;
    }
}
