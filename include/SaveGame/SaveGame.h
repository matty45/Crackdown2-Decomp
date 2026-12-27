// SaveGame's free functions (Crackdown 2). Names and signatures from RuffKing's SaveGame.cpp (CanAutoSave 0x8289CE10,
// Save 0x8289CEE8, AutoSave 0x8289D060, FlagForAutoSave 0x8289CC68, s_nAutoSaveFlags there).
#ifndef SAVEGAME_SAVEGAME_H
#define SAVEGAME_SAVEGAME_H

#include "SaveGame/save_types.h"

namespace SaveGame
{
    extern bool m_bLoadedOk[eSaveType_Num];

    bool IsFlaggedForAutoSave(eSaveType nType);
    void FlagForAutoSave(eSaveType nType);
    void ClearAutoSaveFlag(eSaveType nType);
    bool IsSavingBlocked();
    void SetSavingBlocked(bool bBlocked);
    bool SaveGameLoaded(eSaveType nType);
    bool CanAutoSave(eSaveType nType);          // 0x827677B0
    void Save(eSaveType nType);                 // 0x827678A0
    void Load(eSaveType nType);                 // 0x82767A58
    void AutoSave(eSaveType nType, bool bImmediate); // 0x82767CA0
}

#endif
