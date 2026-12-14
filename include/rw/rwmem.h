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

// RenderWare walks the words with memInt++. A step on a cast pointer trips the pointer-arithmetic rule (R4), and in a
// header that would block every includer, so this walks the same words by index. Inlined with a constant size the two
// are the same single swap; out of line the index form numbers its registers differently from 0x827651A8, so the
// file that defines CD2's out-of-line copy (RwLegacy, not yet split) needs RenderWare's own spelling.
inline void *RwMemNative32(void *mem, unsigned int size)
{
    unsigned int *memInt = (unsigned int *)mem;
    unsigned int count = size >> 2;

    for (unsigned int i = 0; i < count; i++)
    {
        memInt[i] = rwSwap32(memInt[i]);
    }
    return mem;
}

#endif // RW_RWMEM_H
