// STAND-IN: descriptive names are ours. CD2 0x8279AF78 frees the three noise textures created by 0x8279B080
// through the singleton at 0x8380127C. That singleton holds its 8-byte {page count, value} blocks in a vector
// whose begin/end pointers are at +0x248/+0x24C (0x240 holds the last removed block's value), and each texture
// records its page count at +0x20. The layout comes from 0x8279AF78 and 0x8279B080; no reference build has this
// code.
#ifndef unknown_NoiseTextureHeap_H
#define unknown_NoiseTextureHeap_H

#include "cd2/layout.h"
#include "fun_runtime/vector.h"

namespace unknown
{
    struct NoiseTexture
    {
        unsigned char m_unmodelled00[0x20];
        unsigned int m_nPages20;        // 0x20 (name ours)

        CD2_LAYOUT_CHECKS(NoiseTexture,
            CD2_OFFSET(NoiseTexture, m_nPages20, 0x20))
    };

    struct NoiseTextureBlock
    {
        unsigned int m_nPages;          // 0x0 (name ours)
        unsigned int m_nValue;          // 0x4 (name ours)
    };

    struct NoiseTextureHeap
    {
        unsigned char m_unmodelled000[0x240];
        unsigned int m_nLastValue;      // 0x240 (name ours)
        // The vector object starts at 0x244: its allocator slot holds +0..+3, the begin pointer is 0x248 and
        // the end pointer 0x24C (CD2's 0x8279AF78 stores the end through &vector + 8).
        std::vector<NoiseTextureBlock, Fun_Runtime::cAllocator<NoiseTextureBlock> > m_Blocks; // 0x244

        CD2_LAYOUT_CHECKS(NoiseTextureHeap,
            CD2_OFFSET(NoiseTextureHeap, m_nLastValue, 0x240)
            CD2_OFFSET(NoiseTextureHeap, m_Blocks, 0x244))
    };

    // 0x8380127C: the texture-block singleton the noise-volume manager allocates through.
    extern NoiseTextureHeap *g_pNoiseTextureHeap;
}

#endif
