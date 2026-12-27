// GameManagement::cGameModeManager: the running game-mode sessions, the registered arenas and prototypes, the mini-game
// start zones and tiers. Bases, member names and their order are RuffKing's and Burn's (cGameModeManager.h). CD2's
// constructor (0x8283ED08) stores the tables 0x8215B664, 0x8215B670 and 0x8215B688 at +0, +4 and +8 and builds the
// members at the offsets below: the session list, sixteen connected players (Cleanup, 0x8283F1D8, resets their party
// IDs), the start-zone vector, sixteen vectors by mode type and the tier vector. The race counters are read or written
// by AddStartZone (0x82840488), Load (0x82840B30) and OnShutDownLevel (0x8283F030).
#ifndef GAMEMANAGEMENT_CGAMEMODEMANAGER_H
#define GAMEMANAGEMENT_CGAMEMODEMANAGER_H

#include "GDb/cDebugPageHandler.h"
#include "GameManagement/cGMMResourceHolder.h"
#include "GameManagement/cGameMode.h"
#include "GameManagement/cGameModeArena.h"
#include "GameManagement/cGameModePrototype.h"
#include "GameManagement/cGameModeSession.h"
#include "GameManagement/cGameModeStartZone.h"
#include "GameManagement/cMiniGameTier.h"
#include "GameManagement/game_types.h"
#include "PHYSICS/cStuntZoneManager.h"
#include "SaveGame/cLoadSaveObject.h"
#include "cd2/layout.h"
#include "fun_runtime/allocator.h"
#include "fun_runtime/string.h"
#include "fun_runtime/vector.h"
#include "rws/eventhandler.h"
#include <list>

namespace CHARACTER { class cCharacter; }
namespace Damage { class cDamage; }
namespace PHYSICS { class cDynamicPickup; }

namespace GameManagement
{
    // RuffKing's structure.
    struct tConnectedPlayer
    {
        unsigned short m_nPartyID;                              // 0x0
        unsigned char m_nIndex;                                 // 0x2
        bool m_bValid;                                          // 0x3
        bool m_bInParty;                                        // 0x4

        CD2_LAYOUT_CHECKS(tConnectedPlayer,
            CD2_SIZE(tConnectedPlayer, 0x6))
    };

    class cGameModeManager : public GDb::cDebugPageHandler, public RWS::CEventHandler, public SaveGame::cLoadSaveObject
    {
    public:
        typedef std::list<cGameModeSession *, Fun_Runtime::cAllocator<cGameModeSession *> > tGameModeSessionList;

        virtual ~cGameModeManager();
        virtual void HandleEvents(RWS::CMsg &Msg);
        virtual void Load(SaveGame::cLoadStream *pStream);
        virtual void Save(SaveGame::cSaveStream *pStream);

        // The arenas and prototypes are shared by all managers, so their functions are static.
        static int RegisterArena(cGameModeArena *pArena);
        static void UnregisterArena(int ResourceID);
        static int RegisterGameModePrototype(cGameModePrototype *pGameMode);
        static void UnregisterGameModePrototype(int ResourceID);
        static cGameModePrototype *FindGameModePrototype(Fun_Runtime::cString sGameMode);
        static cGameModePrototype *FindGameModePrototype(etGameModeType eType);
        static cGameModePrototype *FindGameModePrototype(int nGUID);
        static cGameModeArena *FindArena(Fun_Runtime::cString sArenaName);
        static cGameModeArena *FindArena(int nGUID);
        static const char *RetParticipantName(int nIndex);

        // RuffKing's names (out of line there); CD2 expands both.
        static cGameModePrototype *RetGameModePrototype(int nGameModeID) { return m_GameModePrototypes[nGameModeID]; }
        static cGameModeArena *RetArena(int nArenaID) { return m_Arenas[nArenaID]; }

        void AddStartZone(cGameModeStartZone *pStartZone);
        // RuffKing's name; CD2 expands it in the console command (0x82841550).
        void ActivateMiniGames()
        {
            if (PHYSICS::STUNT_ZONE::g_pStuntZoneManager)
                PHYSICS::STUNT_ZONE::g_pStuntZoneManager->Activate();
            m_bMiniGamesActive = true;
        }
        void DeactivateMiniGames();
        bool MiniGamesActive() const { return m_bMiniGamesActive; }

        cGameModeSession *RetCampaignGameModeSession() const;
        etGameModeType RetFrontendGameModeType() const;
        // RuffKing's name (a member there). CD2 0x82528920, outside the scaffolded files, takes no argument and reads the
        // manager from the global; before a session starts it answers for the first pending one.
        static etGameModeType RetCurrentGameModeType();
        cGameModeSession *RetCurrentGameModeSession() const;
        // Our name: the newest session of that type the local player takes part in (0x82840710).
        cGameModeSession *RetCurrentGameModeSessionOfType(etGameModeType eType) const;
        // RuffKing's name (out of line there); CD2 expands it in cNonGameBase::Persist (0x82653E88).
        cGameMode *RetCurrentGameMode() const
        {
            cGameModeSession *pSession = RetCurrentGameModeSession();
            return pSession ? pSession->RetGameMode() : 0;
        }
        // RuffKing's name (out of line there); CD2 expands it in cPickupBase::GetActive (0x82709EC8).
        cGameMode *RetCampaignGameMode() const
        {
            cGameModeSession *pSession = RetCampaignGameModeSession();
            return pSession ? pSession->RetGameMode() : 0;
        }
        // Burn's names; CD2 expands them in RetFrontendGameModeType (0x82840610).
        cGameModeSession *RetFrontEndSession() const
        {
            for (tGameModeSessionList::const_iterator it = m_lGameModeSessionList.begin(),
                 itEnd = m_lGameModeSessionList.end(); it != itEnd; ++it)
            {
                if ((*it)->m_eSessionStartMethod == eGMSM_FrontEnd)
                    return *it;
            }
            return 0;
        }
        // Name ours; CD2 expands it, session lookup twice, in the pickup manager (0x8270C3A0, 0x8270C580).
        cGameMode *RetFrontEndGameMode() const
        {
            return RetFrontEndSession() ? RetFrontEndSession()->RetGameMode() : 0;
        }
        cGameModePrototype *RetFrontendGameModePrototype() const
        {
            return RetFrontEndSession() ? RetFrontEndSession()->RetGameMode()->RetPrototype() : 0;
        }
        int RetCurrentArenaGUID() const;
        // Our name: whether the local player's current mode is the horde mode (0x82840878).
        static bool IsInCHordeGame();

        void AddDefaultEquipment(CHARACTER::cCharacter *pCharacter);
        void OnPlayerDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim, const Damage::cDamage &Damage);
        void OnPickupCollected(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter, bool bLocalPlayer);
        void UnlockMiniGameTiers();

        // RuffKing's names; CD2 expands both with cGameModeStartZone::LoadFinishTime.
        void NoteRoadRaceComplete() { ++m_nNumCompleteRoadRaces; }
        void NoteRooftopRaceComplete() { ++m_nNumCompleteRooftopRaces; }

    protected:
        typedef Fun_Runtime::cVector<cGameModeStartZone *> tGameModeStartZoneVec;
        typedef Fun_Runtime::cVector<cMiniGameTier *> tMiniGameTierVec;

        static cGMMResourceHolder<cGameModeArena> m_Arenas;                 // CD2 0x8392D444
        static cGMMResourceHolder<cGameModePrototype> m_GameModePrototypes; // CD2 0x8392D460

        tGameModeSessionList m_lGameModeSessionList;            // 0xC
        tConnectedPlayer m_aConnectedPlayerIDs[16];             // 0x18
        cGameModeStartZone *m_pLocalPlayerStartZone;            // 0x78
        tGameModeStartZoneVec m_vGameModeStartZones;            // 0x7C
        tGameModeStartZoneVec m_vStartZones[eGM_Max];           // 0x8C
        unsigned int m_nLastTickTimeMS;                         // 0x18C
        float m_fRealDeltaTime;                                 // 0x190
        unsigned char m_nConnectedPlayers;                      // 0x194
        bool m_bRenderGameModeScores;                           // 0x195
        bool m_bMiniGamesActive;                                // 0x196
        tMiniGameTierVec m_vMiniGameTiers;                      // 0x198
        unsigned char m_nNumRoadRaces;                          // 0x1A8
        unsigned char m_nNumRooftopRaces;                       // 0x1A9
        unsigned char m_nNumWingsuitRaces;                      // 0x1AA
        unsigned char m_nNumCompleteRoadRaces;                  // 0x1AB
        unsigned char m_nNumCompleteRooftopRaces;               // 0x1AC
        unsigned char m_nNumCompleteWingsuitRaces;              // 0x1AD
        unsigned int m_nMigratingHostTime;                      // 0x1B0

        CD2_LAYOUT_CHECKS(cGameModeManager,
            CD2_OFFSET(cGameModeManager, m_lGameModeSessionList, 0xC)
            CD2_OFFSET(cGameModeManager, m_aConnectedPlayerIDs, 0x18)
            CD2_OFFSET(cGameModeManager, m_pLocalPlayerStartZone, 0x78)
            CD2_OFFSET(cGameModeManager, m_vGameModeStartZones, 0x7C)
            CD2_OFFSET(cGameModeManager, m_vStartZones, 0x8C)
            CD2_OFFSET(cGameModeManager, m_nConnectedPlayers, 0x194)
            CD2_OFFSET(cGameModeManager, m_vMiniGameTiers, 0x198)
            CD2_OFFSET(cGameModeManager, m_nNumRoadRaces, 0x1A8)
            CD2_OFFSET(cGameModeManager, m_nMigratingHostTime, 0x1B0))
    };

    // RuffKing's and Burn's accessor of cGameModeManager.cpp's file static g_pGameModeManager (CD2 0x83801614). CD2
    // expands it everywhere and keeps no copy.
    cGameModeManager *RetGameModeManager();

    inline void cGameModeStartZone::LoadFinishTime(unsigned int nFinishTime_msec)
    {
        m_nBestFinishTime_msec = nFinishTime_msec;
        TryToUnlockMissionTier();
        if (m_nBestFinishTime_msec != -1 && RetGameModePrototype())
        {
            switch (RetGameModePrototype()->RetType())
            {
            case eGM_RooftopRace:
                RetGameModeManager()->NoteRooftopRaceComplete();
                break;
            case eGM_RoadRace:
                RetGameModeManager()->NoteRoadRaceComplete();
                break;
            }
        }
    }
}

#endif // GAMEMANAGEMENT_CGAMEMODEMANAGER_H
