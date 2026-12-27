// Network::Lobby: STAND-IN for the pending-session list. RuffKing names the namespace, the structure, the list and both
// accessors (its PendingSession is 0x28 bytes; the first three members are at the same offsets). CD2's
// cGameModeManager::RetFrontendGameModeType (0x82840610) expands both: it divides the list's length by 0x34, copies the
// first 0x34-byte entry and reads its mode at +4. The vector is at 0x8392BC20.
#ifndef NETWORK_LOBBY_H
#define NETWORK_LOBBY_H

#include "cd2/layout.h"
#include "fun_runtime/vector.h"

namespace Network
{
    namespace Lobby
    {
        struct PendingSession
        {
            unsigned char m_nID;                                // 0x0
            int m_nMode;                                        // 0x4
            int m_nArena;                                       // 0x8
            unsigned char m_unmodelledC[0x34 - 0xC];

            CD2_LAYOUT_CHECKS(PendingSession,
                CD2_SIZE(PendingSession, 0x34)
                CD2_OFFSET(PendingSession, m_nMode, 0x4))
        };

        typedef Fun_Runtime::cVector<PendingSession> tPendingSessionList;

        extern tPendingSessionList m_PendingSessions;

        inline int RetNumPendingSessions() { return m_PendingSessions.size(); }
        inline void RetPendingSession(unsigned char nSessionID, PendingSession *pPendingSession)
        {
            XMemCpy(pPendingSession, &m_PendingSessions[nSessionID], sizeof(PendingSession));
        }
    }
}

#endif
