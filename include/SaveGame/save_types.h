// Enum type names and values from RuffKing's save-stream declarations. cTimeOfDay's destructor (0x82774280)
// clears type 2, chunk 2, and its registration uses eSaveType_City/eSaveChunk_TimeOfDay, so these are the values.
#ifndef SAVEGAME_SAVE_TYPES_H
#define SAVEGAME_SAVE_TYPES_H

namespace SaveGame
{
    enum eSaveType { eSaveType_Options = 0, eSaveType_Agent, eSaveType_City };
    enum eSaveChunk { eSaveChunk_TimeOfDay = 2, eSaveChunk_Options = 16 };
}

#endif
