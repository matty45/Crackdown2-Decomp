// STAND-IN: GameManagement::cGameModeSession. The reference class derives from cReplicatedClass and
// Network::cNetRoleObject and holds its game mode at +0x24C (RuffKing cGameModeSession.h); CD2's cTagParticipant
// methods (0x82853BC0, 0x828545D0, 0x82854720) read that pointer at 0x24C, which this layout reproduces. The fields
// between the net-role base and it are not modelled yet.
#ifndef GAMEMANAGEMENT_CGAMEMODESESSION_H
#define GAMEMANAGEMENT_CGAMEMODESESSION_H

#include "network/cReplicatedClass.h"
#include "network/netrole.h"
#include "cd2/layout.h"

namespace CHARACTER { class cCharacter; }
namespace Fun_Runtime
{
    class Mtx;
    class Vec3;
}
namespace PLAYER { class cPlayer; }

namespace GameManagement
{
    class cGameMode;
    class cGameModeSpawnPoint;
    class cGameModeArena;
    class cGameModeParticipant;

    // RuffKing's enum.
    enum etGMMStatus
    {
        eGMMS_NotInGame = 0,
        eGMMS_PreGame,
        eGMMS_InGame,
        eGMMS_PostGame,
        eGMMS_Max,
    };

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
        // RuffKing's members, at the same offsets in CD2: 0x822CA300 tests the entry of the participant list that the
        // node ID selects, 0x8283F2D8 writes the last host's ID, and 0x8252DB88 compares the status with 3 before it
        // detaches the debug-camera body.
        unsigned char m_nLastHostID;                            // 0x258
        cGameModeParticipant *m_vParticipantList[16];           // 0x25C
        unsigned char m_nNumParticipants;                       // 0x29C
        unsigned char m_unmodelled2A0[0x2D0 - 0x2A0];
        etGMMStatus m_eGameModeStatus;                          // 0x2D0
        unsigned char m_unmodelled2D4[0x460 - 0x2D4];
        // RuffKing's name (0x314 there): 0x82844B28 sets flag 2 when the last participant leaves.
        unsigned int m_nPendingDeletionFlags;                   // 0x460

        // RuffKing's name; inline there.
        cGameModeParticipant *RetParticipant(int nIndex) const
        {
            if (nIndex != 0xFF)
                return m_vParticipantList[nIndex];
            return 0;
        }
        // RuffKing's name (out of line there); CD2 expands it in cGameModeManager::RetCurrentGameModeSession
        // (0x822CA300).
        // Burn's names. The accessors, not the members, give CD2's second null test in callers that write
        // `pSession ? pSession->RetGameMode() : 0` (0x82840878, 0x828407E8).
        cGameMode *RetGameMode() const { return m_pGameMode; }
        cGameModeArena *RetArena() const { return m_pArena; }
        bool IsLocalPlayerParticipating() const
        {
            if (IsAuthority())
                return RetParticipant(m_nNodeID) != 0;
            return true;
        }
        // RuffKing's names: the console commands that show and end the post-game camera (0x82841608, 0x82841660) call
        // 0x828467E8 and 0x828469C8.
        void InitPostGameCamera(int nMarker);
        // RuffKing's names. CD2 0x82847088; 0x82845E58, which fills in the transform of one of the arena's pickup spawn
        // points and returns whether there is one (RuffKing's also takes the pickup type); 0x828458F8 (RuffKing's also takes
        // a minimum number of candidates). IsGameInProgress is out of line there; CD2 expands it (0x82852A10).
        cGameModeParticipant *RetParticipant(const CHARACTER::cCharacter *pCharacter) const;
        bool GetRandPickupSpawnPoint(Fun_Runtime::Mtx &mXForm) const;
        cGameModeSpawnPoint *GetDistanceRankedSpawnPoint(Fun_Runtime::Mtx &mXForm, PLAYER::cPlayer *pPlayer,
                                                         const Fun_Runtime::Vec3 &vPosition) const;
        bool IsGameInProgress() const
        {
            return m_eGameModeStatus > eGMMS_NotInGame && m_eGameModeStatus <= eGMMS_InGame;
        }
        void TermPostGameCamera();
        // Name ours: the node ID of the session's host, a byte in the network messages (cTagGameMode, 0x828521C8).
        unsigned char RetHostID() const { return static_cast<unsigned char>(m_nNodeID); }


        CD2_LAYOUT_CHECKS(cGameModeSession,
            CD2_OFFSET(cGameModeSession, m_pGameMode, 0x24C)
            CD2_OFFSET(cGameModeSession, m_pArena, 0x250)
            CD2_OFFSET(cGameModeSession, m_eSessionStartMethod, 0x254)
            CD2_OFFSET(cGameModeSession, m_nLastHostID, 0x258)
            CD2_OFFSET(cGameModeSession, m_vParticipantList, 0x25C)
            CD2_OFFSET(cGameModeSession, m_nNumParticipants, 0x29C)
            CD2_OFFSET(cGameModeSession, m_eGameModeStatus, 0x2D0)
            CD2_OFFSET(cGameModeSession, m_nPendingDeletionFlags, 0x460))
    };
}

#endif
