// RenderWare memory/stream byte-order helpers as Crackdown 2's RW4/RWS code uses them.
// Stream data (e.g. RWS attribute payloads) is little-endian; on the big-endian Xbox 360 RwMemNative32 swaps it in place.
// RwMemNative32 is RenderWare 3.7's (babinary.c, with RWNATIVELONG = RWLONGSWAP on a big-endian build). CD2's
// out-of-line copy at 0x827651A8, in the game's RwLegacy port, is byte-exact with RenderWare's body compiled unedited.
// It is declared inline here because CD2's link inlines it into many callers (LTCG); every caller in this repository
// passes a constant size of 4, which folds the loop to one swap (byte-exact in
// GangManager::cFactionConfigData::HandleAttributes). The 32-bit swap helper's real name is unknown; its expression is
// RWLONGSWAP's.
#ifndef RW_RWMEM_H
#define RW_RWMEM_H

inline unsigned int rwSwap32(unsigned int x)
{
    return (x >> 24) | ((x >> 8) & 0xFF00) | ((x << 8) & 0xFF0000) | (x << 24);
}

// RenderWare's own body, unedited but for the swap macro. The shape has to be CD2's, not only the result: c2 weighs an
// expansion by this function's compiled size, and its temporaries number the symbols of every caller that expands it.
// CHARACTER::cStrengthSkillProfile::HandleAttributes (0x8255A788) expands it for its first 92 attributes and calls
// 0x827651A8 for the other 140, and AI::cMission::HandleAttributes (0x824596C8) and
// VFX::cScatterMeshResources::HandleAttributes (0x8224C280) are both exact only with it: 18 loops that walk the words by
// index each miss one of the two (2026-12-25).
// The memInt++ of RenderWare's loop is an approved exception to R4 (tools/cd2.py LINE_EXCEPTIONS).
inline void *RwMemNative32(void *mem, unsigned int size)
{
    unsigned int *memInt = (unsigned int *)mem;

    for (size >>= 2; size > 0; size--)
    {
        *memInt = (*memInt >> 24) | ((*memInt >> 8) & 0xFF00) | ((*memInt << 8) & 0xFF0000) | (*memInt << 24);
        memInt++;
    }
    return mem;
}

#endif // RW_RWMEM_H
