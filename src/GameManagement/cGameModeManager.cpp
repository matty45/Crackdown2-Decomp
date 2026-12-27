// GameManagement::cGameModeManager (RuffKing's cgamemodemanager.cpp): the running game-mode sessions, the arenas and the
// game-mode prototypes. Names are RuffKing's or Burn's unless a comment says otherwise.
// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "CHARACTER/cCharacter.h"
#include "Cmd/cConsoleCommand.h"
#include "Damage/cDamage.h"
#include "GameManagement/cCampaignGameModePrototype.h"
#include "GameManagement/cGameMode.h"
#include "GameManagement/cGameModeManager.h"
#include "GameManagement/cGameModePrototype.h"
#include "GameManagement/renegadesdebug.h"
#include "fun_runtime/allocator_impl.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"
#include "network/lobby.h"
#include <stdlib.h>

namespace GameManagement
{
    cGMMResourceHolder<cGameModeArena> cGameModeManager::m_Arenas;
    cGMMResourceHolder<cGameModePrototype> cGameModeManager::m_GameModePrototypes;
    static cGameModeManager *g_pGameModeManager;

    cGameModeManager *RetGameModeManager()
    {
        return g_pGameModeManager;
    }

    // CD2 0x82840028.
    cGameModePrototype *cGameModeManager::FindGameModePrototype(Fun_Runtime::cString sGameMode)
    {
        return m_GameModePrototypes.Find(sGameMode);
    }

    // CD2 0x828400B0.
    cGameModePrototype *cGameModeManager::FindGameModePrototype(etGameModeType eType)
    {
        int nNumGameModes = m_GameModePrototypes.Size();
        for (int i = 0; i < nNumGameModes; ++i)
        {
            cGameModePrototype *pPrototype = RetGameModePrototype(i);
            if (pPrototype->RetType() == eType)
                return pPrototype;
        }
        return 0;
    }

    // CD2 0x823B3EC8.
    cGameModePrototype *cGameModeManager::FindGameModePrototype(int nGUID)
    {
        int nNumGameModes = m_GameModePrototypes.Size();
        for (int i = 0; i < nNumGameModes; ++i)
        {
            cGameModePrototype *pPrototype = RetGameModePrototype(i);
            if (pPrototype && pPrototype->InqInstanceId()->m_Data[3] == nGUID)
                return pPrototype;
        }
        return 0;
    }

    // CD2 0x82840138.
    cGameModeArena *cGameModeManager::FindArena(Fun_Runtime::cString sArenaName)
    {
        return m_Arenas.Find(sArenaName);
    }

    // CD2 0x828401C0.
    cGameModeArena *cGameModeManager::FindArena(int nGUID)
    {
        int nNumArenas = m_Arenas.Size();
        for (int i = 0; i < nNumArenas; ++i)
        {
            cGameModeArena *pArena = RetArena(i);
            if (pArena->InqInstanceId()->m_Data[3] == nGUID)
                return pArena;
        }
        return 0;
    }

    // CD2 0x82274588.

    // CD2 0x82840488.
    void cGameModeManager::AddStartZone(cGameModeStartZone *pStartZone)
    {
        m_vGameModeStartZones.push_back(pStartZone);
        if (pStartZone->RetGameModePrototype())
        {
            m_vStartZones[pStartZone->RetGameModePrototype()->RetType()].push_back(pStartZone);
            switch (pStartZone->RetGameModePrototype()->RetType())
            {
            case eGM_RooftopRace:
                ++m_nNumRooftopRaces;
                break;
            case eGM_RoadRace:
                ++m_nNumRoadRaces;
                break;
            }
        }
    }

    // CD2 0x82840570: the first session when it is a campaign, or CD2's Keys to the City.
    cGameModeSession *cGameModeManager::RetCampaignGameModeSession() const
    {
        if (m_lGameModeSessionList.size() != 0)
        {
            cGameModeSession *pGameModeSession = m_lGameModeSessionList.front();
            if (pGameModeSession && (pGameModeSession->m_pGameMode->RetType() == eGM_Campaign ||
                                     pGameModeSession->m_pGameMode->RetType() == eGM_KeysToTheCity))
                return pGameModeSession;
        }
        return 0;
    }

    // CD2 0x82840610: the running front-end session's mode or, before it starts, that of the first pending session.
    etGameModeType cGameModeManager::RetFrontendGameModeType() const
    {
        cGameModePrototype *pPrototype = RetGameModeManager()->RetFrontendGameModePrototype();
        if (!pPrototype && Network::Lobby::RetNumPendingSessions() > 0)
        {
            Network::Lobby::PendingSession Session;
            Network::Lobby::RetPendingSession(0, &Session);
            pPrototype = FindGameModePrototype(Session.m_nMode);
        }
        return pPrototype ? pPrototype->RetType() : eGM_Invalid;
    }

    // CD2 0x822CA300: the newest session the local player takes part in.
    cGameModeSession *cGameModeManager::RetCurrentGameModeSession() const
    {
        if (m_lGameModeSessionList.size() == 0)
            return 0;
        for (tGameModeSessionList::const_reverse_iterator it = m_lGameModeSessionList.rbegin();
            it != m_lGameModeSessionList.rend(); ++it)
        {
            cGameModeSession *pGameModeSession = *it;
            if (pGameModeSession->IsLocalPlayerParticipating())
                return pGameModeSession;
        }
        return 0;
    }

    // CD2 0x82840710.
    cGameModeSession *cGameModeManager::RetCurrentGameModeSessionOfType(etGameModeType eType) const
    {
        if (m_lGameModeSessionList.size() == 0)
            return 0;
        for (tGameModeSessionList::const_reverse_iterator it = m_lGameModeSessionList.rbegin(),
                                                          end = m_lGameModeSessionList.rend();
            it != end; ++it)
        {
            if ((*it)->IsLocalPlayerParticipating())
            {
                cGameMode *pGameMode = (*it)->m_pGameMode;
                if (pGameMode && pGameMode->RetType() == eType)
                    return *it;
            }
        }
        return 0;
    }

    // CD2 0x828407E8: the current session's arena, if it is registered, by its GUID.
    int cGameModeManager::RetCurrentArenaGUID() const
    {
        cGameModeSession *pGameModeSession = RetCurrentGameModeSession();
        cGameModeArena *pArena = pGameModeSession ? pGameModeSession->RetArena() : 0;
        if (pArena)
        {
            int nNumArenas = m_Arenas.Size();
            for (int i = 0; i < nNumArenas; ++i)
            {
                if (pArena == RetArena(i))
                    return pArena->InqInstanceId()->m_Data[3];
            }
        }
        return -1;
    }

    // CD2 0x82840878.
    bool cGameModeManager::IsInCHordeGame()
    {
        cGameMode *pGameMode = RetGameModeManager()->RetCurrentGameMode();
        if (pGameMode && pGameMode->RetType() == eGM_CHorde)
            return true;
        return false;
    }

    // CD2 0x828408E0: the newest session that forces equipment gives it, once.
    void cGameModeManager::AddDefaultEquipment(CHARACTER::cCharacter *pCharacter)
    {
        bool bEquipmentAdded = false;
        for (tGameModeSessionList::reverse_iterator it = m_lGameModeSessionList.rbegin(),
                                                    end = m_lGameModeSessionList.rend();
            it != end; ++it)
        {
            cGameModeSession *pGameModeSession = *it;
            if (pGameModeSession->IsLocalPlayerParticipating())
            {
                if (pGameModeSession->m_pGameMode->RetPrototype()->IsForcingEquipment() && !bEquipmentAdded)
                {
                    pGameModeSession->m_pGameMode->AddDefaultEquipment(pCharacter);
                    bEquipmentAdded = true;
                }
                if (pGameModeSession->m_pGameMode->RetPrototype()->IsForcingInfiniteAmmo())
                {
                    pCharacter->m_flags2815 |= 0x10;
                    if (bEquipmentAdded)
                        break;
                }
            }
        }
    }

    // CD2 0x828409D0: someone killed by their own damage is their own killer.
    void cGameModeManager::OnPlayerDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                        const Damage::cDamage &Damage)
    {
        if (Damage.RetInstigator() == pVictim)
            pKiller = pVictim;
        for (tGameModeSessionList::iterator it = m_lGameModeSessionList.begin(); it != m_lGameModeSessionList.end(); ++it)
            (*it)->m_pGameMode->OnPlayerDied(pKiller, pVictim, Damage);
    }

    // CD2 0x82840A58.
    void cGameModeManager::OnPickupCollected(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                             bool bLocalPlayer)
    {
        for (tGameModeSessionList::iterator it = m_lGameModeSessionList.begin(); it != m_lGameModeSessionList.end(); ++it)
            (*it)->m_pGameMode->OnPickupCollected(pPickup, pCharacter, bLocalPlayer);
    }

    // CD2 0x82840AC0.
    void cGameModeManager::UnlockMiniGameTiers()
    {
        for (tMiniGameTierVec::iterator it = m_vMiniGameTiers.begin(); it != m_vMiniGameTiers.end(); ++it)
        {
            cMiniGameTier *pTier = *it;
            do
            {
                pTier->Unlock();
                pTier = pTier->RetNextTier();
            } while (pTier);
        }
    }

    // CD2 0x82840B30.
    void cGameModeManager::Load(SaveGame::cLoadStream *pStream)
    {
        unsigned int nNumStartZones = 0;
        pStream->ReadUInt32(nNumStartZones);
        unsigned int nSize = m_vGameModeStartZones.size();
        for (unsigned int i = 0; i < nNumStartZones; ++i)
        {
            if (i < nSize)
            {
                unsigned int nFinishTime_msec = -1;
                pStream->ReadUInt32(nFinishTime_msec);
                m_vGameModeStartZones[i]->LoadFinishTime(nFinishTime_msec);
            }
        }
    }

    // CD2 0x82840C50.
    void cGameModeManager::Save(SaveGame::cSaveStream *pStream)
    {
        pStream->WriteUInt32(static_cast<unsigned int>(m_vGameModeStartZones.size()));
        for (tGameModeStartZoneVec::iterator it = m_vGameModeStartZones.begin(), end = m_vGameModeStartZones.end();
            it != end; ++it)
        {
            if (*it)
                pStream->WriteUInt32((*it)->RetBestFinishTime_msec());
        }
    }

    static Cmd::cConsoleCommand ToggleMiniGamesCmd;
    static Cmd::cConsoleCommand StartTierCmd;
    static Cmd::cConsoleCommand UnlockMiniGameTiersCmd;
    static Cmd::cConsoleCommand DoCameraCutCmd;
    static Cmd::cConsoleCommand CancelCameraCutCmd;
    static Cmd::cConsoleCommand ToggleRenegadesDebugCmd; // our name, after the command

    // CD2 0x82841550.
    void ToggleMiniGames(void *, wchar_t *cmdLine)
    {
        if (RetGameModeManager()->MiniGamesActive())
            RetGameModeManager()->DeactivateMiniGames();
        else
            RetGameModeManager()->ActivateMiniGames();
    }

    // CD2 0x828415C0.
    void StartTier(void *, wchar_t *cmdLine)
    {
        int nTier = _wtoi(cmdLine);
        if (nTier >= 0)
            cCampaignGameModePrototype::ms_nDefaultMissionTier = nTier;
    }

    // CD2 0x828415F8.
    void UnlockMiniGameTiersFunc(void *, wchar_t *cmdLine)
    {
        RetGameModeManager()->UnlockMiniGameTiers();
    }

    // CD2 0x82841608.
    void DoCameraCutFunc(void *, wchar_t *cmdLine)
    {
        if (RetGameModeManager()->RetCurrentGameModeSession())
        {
            int nMarker = _wtoi(cmdLine);
            if (nMarker >= 0)
                RetGameModeManager()->RetCurrentGameModeSession()->InitPostGameCamera(nMarker);
        }
    }

    // CD2 0x82841660.
    void CancelCameraCutFunc(void *, wchar_t *cmdLine)
    {
        if (RetGameModeManager()->RetCurrentGameModeSession())
            RetGameModeManager()->RetCurrentGameModeSession()->TermPostGameCamera();
    }

    // CD2 0x828416A0 (name ours, after the command).
    void ToggleRenegadesDebug(void *, wchar_t *cmdLine)
    {
        g_bRenegadesDebug = !g_bRenegadesDebug;
    }

    // CD2 0x828416B8.
    void InitDebug()
    {
        ToggleMiniGamesCmd.Add(L"toggleminigames", ToggleMiniGames, 0, L"", L"GameManagement", false, 0);
        StartTierCmd.Add(L"starttier", StartTier, 0,
                         L"Overrides the initial mission tier for campaign games. Usage: starttier <TierIndex>",
                         L"GameManagement", false, 0);
        UnlockMiniGameTiersCmd.Add(L"unlockminigametiers", UnlockMiniGameTiersFunc, 0, L"", L"GameManagement", false, 0);
        DoCameraCutCmd.Add(L"testpgc", DoCameraCutFunc, 0, L"", L"GameManagement", false, 0);
        CancelCameraCutCmd.Add(L"cancelpgc", CancelCameraCutFunc, 0, L"", L"GameManagement", false, 0);
        ToggleRenegadesDebugCmd.Add(L"togglerenegadesdebug", ToggleRenegadesDebug, 0, L"", L"GameManagement", false, 0);
    }

    // CD2 expands these four where they are called and keeps only the holder's functions: here RegisterResource, 0x828418A8.
    int cGameModeManager::RegisterArena(cGameModeArena *pArena)
    {
        return m_Arenas.RegisterResource(pArena);
    }

    // UnregisterResource: CD2 0x82841A10.
    void cGameModeManager::UnregisterArena(int ResourceID)
    {
        m_Arenas.UnregisterResource(ResourceID);
    }

    // RegisterResource: CD2 0x82841B00.
    int cGameModeManager::RegisterGameModePrototype(cGameModePrototype *pGameMode)
    {
        return m_GameModePrototypes.RegisterResource(pGameMode);
    }

    // UnregisterResource: CD2 0x82841C68.
    void cGameModeManager::UnregisterGameModePrototype(int ResourceID)
    {
        m_GameModePrototypes.UnregisterResource(ResourceID);
    }
}
