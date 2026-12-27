// SaveGame/cSaveGameManager.cpp: RuffKing's and Burn's Libraries/Shared/SaveGame/cSaveGameManager.cpp, only the manager's
// pointer and its accessor. CD2 expands the accessor into every caller and keeps no copy, so this file has no functions
// in config/matched_functions.json. The pointer is not SaveGame.cpp's: there, Save (0x827678A0) addresses its statics off
// the auto-save flags and CanAutoSave (0x827677B0) off this pointer, as LTCG does only when another object defines it.
#include "SaveGame/cSaveGameManager.h"

namespace SaveGame
{
    static cSaveGameManager *g_pSaveGameManager; // CD2 0x83800FF0

    cSaveGameManager *GetSaveGameManager()
    {
        return g_pSaveGameManager;
    }
}
