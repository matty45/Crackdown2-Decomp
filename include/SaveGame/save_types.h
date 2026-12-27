// Enum type names and values from RuffKing's save-stream declarations. cTimeOfDay's destructor (0x82774280)
// clears type 2, chunk 2, and its registration uses eSaveType_City/eSaveChunk_TimeOfDay, so these are the values.
#ifndef SAVEGAME_SAVE_TYPES_H
#define SAVEGAME_SAVE_TYPES_H

namespace SaveGame
{
    enum eSaveType { eSaveType_Options = 0, eSaveType_Agent, eSaveType_City, eSaveType_Num };
    // CD2's streams end with chunk 0 (Save, 0x827678A0) and use 24 for "no chunk" (cSaveStream::EndChunk, 0x822AFE78).
    enum eSaveChunk
    {
        eSaveChunk_EOF = 0,
        eSaveChunk_TimeOfDay = 2,
        eSaveChunk_Pickups = 9,         // cPickupManager's constructor (0x8270B448)
        eSaveChunk_Options = 16,
        eSaveChunk_Num = 24
    };
}

#endif
