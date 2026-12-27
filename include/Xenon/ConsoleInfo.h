// Xenon/ConsoleInfo.h: a console of the session and its players (Burn's Xenon/consoleinfo.h, 0x100 bytes), and this
// console, which adds what only it knows about its players. Only m_kUserState is checked against CD2: the sign-in
// functions index it from +0x100 of the object m_pConsoleInfo points at (Session::IsSignedInGold, 0x823AF860).
#ifndef XENON_CONSOLEINFO_H
#define XENON_CONSOLEINFO_H

#include <xtl.h>
#include "cd2/layout.h"

namespace Xenon
{
    enum eUserState
    {
        eUserState_NotSignedIn,
        eUserState_SignedInLocal,
        eUserState_SignedInOnline,
        eUserState_SignedInGuest,
        eUserState_SignedInOnlineGold,
    };

    class ConsoleInfo
    {
    public:
        unsigned char m_nNodeID;                        // 0x0
        unsigned long long m_nConnectionID;             // 0x8
        in_addr m_ipAddress;                            // 0x10
        XNADDR m_xnAddress;                             // 0x14
        unsigned long m_dwLastActivity;                 // 0x38
        bool m_bIsLocal;                                // 0x3C
        bool m_bWantsToMigrate;                         // 0x3D
        bool m_bHasAcceptedHosting;                     // 0x3E
        bool m_bWasInvited;                             // 0x3F
        unsigned char m_nSessionOwner;                  // 0x40
        unsigned char m_nPlayers;                       // 0x41
        char m_sGamerTag[4][16];                        // 0x42
        unsigned long long m_xuid[4];                   // 0x88
        bool m_bIsPrivate[4];                           // 0xA8
        bool m_bHasVoice[4];                            // 0xAC
        bool m_bIsMicConnected[4];                      // 0xB0
        bool m_bVoteToSkip[4];                          // 0xB4
        unsigned char m_nUserID[4];                     // 0xB8
        bool m_bVoiceBlocked[4][4];                     // 0xBC
        bool m_bVoiceBlockedByRemote[4][4];             // 0xCC
        bool m_bIsMutedByMe[4][4];                      // 0xDC
        bool m_bCanCommunicate[4][4];                   // 0xEC
    };

    class ConsoleInfoLocal : public ConsoleInfo
    {
    public:
        eUserState m_kUserState[4];                     // 0x100
        unsigned long long m_xuidOffline[4];            // 0x110
        bool m_bHasUserChanged[4];                      // 0x130
        bool m_isParticipating[4];                      // 0x134
        bool m_isLiveEnabled[4];                        // 0x138

        CD2_LAYOUT_CHECKS(ConsoleInfoLocal, CD2_OFFSET(ConsoleInfoLocal, m_kUserState, 0x100))
    };

    extern ConsoleInfoLocal *m_pConsoleInfo;            // CD2 0x8380195C

    // RuffKing's, out of line in its XenonXDK.obj (0x82AEF108); CD2 expands it into the session's sign-in tests.
    inline eUserState RetUserState(unsigned char nUserID)
    {
        if (nUserID < 4)
            return m_pConsoleInfo->m_kUserState[nUserID];
        return eUserState_NotSignedIn;
    }
}

#endif
