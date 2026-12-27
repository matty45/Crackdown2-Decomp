// SaveGame/SaveGameVersion.h (RuffKing's name): for each save type, the oldest version that still loads and the version
// written.
#ifndef SAVEGAME_SAVEGAMEVERSION_H
#define SAVEGAME_SAVEGAMEVERSION_H

#include "SaveGame/save_types.h"

namespace SaveGame
{
    struct SaveGameVersionInfo
    {
        unsigned int m_MinCompatibleVersion;    // 0x0
        unsigned int m_Version;                 // 0x4
    };

    // CD2 0x83205FE8.
    extern SaveGameVersionInfo g_SaveGameVersions[eSaveType_Num];
}

#endif
