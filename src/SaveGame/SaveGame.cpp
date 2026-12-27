// SaveGame/SaveGame.cpp: RuffKing's Libraries/Shared/SaveGame/SaveGame.cpp. Its text range and the evidence for it are
// in config/splits.txt.
#include "SaveGame/SaveGame.h"
#include "SaveGame/SaveGameVersion.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveGameManager.h"
#include "SaveGame/cSaveStream.h"
#include "GameManagement/cGameModeManager.h"
#include "Session/Session.h"
#include "Xenon/Content.h"
#include "network/SNetGlobalData.h"

namespace SaveGame
{
    // RuffKing's name: one bit for each save type waiting for its automatic save (CD2 0x83800FBA).
    static unsigned char s_nAutoSaveFlags;
    // CD2 0x83800FBB (name ours): CanAutoSave (0x827677B0) and Save (0x827678A0) do nothing while it is set. It is a file
    // static, as both address it off the statics beside it.
    static bool g_bSavingBlocked;
    // RuffKing's name, static there: whether each type's last load succeeded. CD2's, 0x8377ADD8, lies too far from the
    // statics above for one base register to reach both, which a small link reproduces only for a global.
    bool m_bLoadedOk[eSaveType_Num];

    // RuffKing's three names. CD2 expands them.
    bool IsFlaggedForAutoSave(eSaveType nType)
    {
        return (s_nAutoSaveFlags & (1 << nType)) != 0;
    }

    void FlagForAutoSave(eSaveType nType)
    {
        s_nAutoSaveFlags |= 1 << nType;
    }

    void ClearAutoSaveFlag(eSaveType nType)
    {
        s_nAutoSaveFlags &= ~(1 << nType);
    }

    // Names ours. CD2 expands both: the level loader (0x82914268) clears the flag and 0x82869528 sets it.
    bool IsSavingBlocked()
    {
        return g_bSavingBlocked;
    }

    void SetSavingBlocked(bool bBlocked)
    {
        g_bSavingBlocked = bBlocked;
    }

    // RuffKing's name. CD2 expands it, in 0x823B6D18 and 0x82844398.
    bool SaveGameLoaded(eSaveType nType)
    {
        return m_bLoadedOk[nType];
    }

    bool CanAutoSave(eSaveType nType)
    {
        if (IsSavingBlocked())
            return false;
        if (!GameManagement::RetGameModeManager()->RetCurrentGameMode())
            return nType == eSaveType_Options;
        bool bPermitted = GetSaveGameManager()->IsAutoSavePermitted();
        GameManagement::cGameMode *pGameMode = GameManagement::RetGameModeManager()->RetCurrentGameMode();
        if (bPermitted && (pGameMode->RetPrototype()->RetAutoSaveFlags() & (1 << nType)))
            return nType == eSaveType_City ? Network::IsHost() : true;
        return false;
    }

    void Save(eSaveType nType)
    {
        if (IsSavingBlocked())
            return;
        cSaveGameManager *pSGM = GetSaveGameManager();
        if (Content::IsSelected(nType) && Session::IsSignedInProfile())
        {
            cSaveStream *pStream = new cSaveStream(g_SaveGameVersions[nType].m_Version, nType);
            pSGM->Save(pStream);
            Content::WriteSave(Session::RetUserID(), nType, pStream->Data(), pStream->DataSize());
            Content::SetVersionNumber(nType, g_SaveGameVersions[nType].m_Version);
            delete pStream;
        }
        ClearAutoSaveFlag(nType);
    }

    void Load(eSaveType nType)
    {
        if (IsFlaggedForAutoSave(nType))
            AutoSave(nType, true);
        cSaveGameManager *pSGM = GetSaveGameManager();
        m_bLoadedOk[nType] = false;
        if (Content::IsSelected(nType) && Content::HasReadCache(nType) && Session::IsSignedInProfile())
        {
            cLoadStream *pStream = new cLoadStream(Content::RetReadCache(nType), Content::RetReadCacheSize(nType),
                g_SaveGameVersions[nType].m_Version, g_SaveGameVersions[nType].m_MinCompatibleVersion, nType);
            bool bLoaded = pSGM->Load(pStream);
            Content::SetVersionNumber(nType, pStream->RetVersion());
            delete pStream;
            Content::ClearReadCache(nType);
            m_bLoadedOk[nType] = bLoaded;
        }
    }

    void AutoSave(eSaveType nType, bool bImmediate)
    {
        bool bCanAutoSave;
        if (nType < 3)
            bCanAutoSave = CanAutoSave(nType);
        else
            bCanAutoSave = false;
        if (bCanAutoSave)
        {
            if (bImmediate)
                Save(nType);
            else
                FlagForAutoSave(nType);
        }
    }
}
