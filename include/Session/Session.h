// Session/Session.h: the signed-in player. STAND-IN: names from RuffKing's Session.cpp (RetUserID, IsSignedInProfile,
// IsSignedInGold).
#ifndef SESSION_SESSION_H
#define SESSION_SESSION_H

namespace Session
{
    // CD2 0x83092604 (name ours): the controller whose player started the game.
    extern int g_nUserID;
    inline int RetUserID() { return g_nUserID; }
    // CD2 0x82253390.
    bool IsSignedInProfile();
    // CD2 0x823AF860.
    bool IsSignedInGold();
}

#endif
