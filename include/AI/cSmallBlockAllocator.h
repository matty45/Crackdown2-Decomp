// AI::cSmallBlockAllocator: STAND-IN layout and inline allocation. RuffKing/Burn name the class and its
// fields (cSmallBlockAllocator, 28 bytes); CD2's inlined AllocSmallBlock in 0x82536C50 reads the same
// offsets: next free block +4, memory type +8, small-block size +0x10 and the count +0x18.
#ifndef AI_CSMALLBLOCKALLOCATOR_H
#define AI_CSMALLBLOCKALLOCATOR_H

#include "cd2/layout.h"

namespace AI
{
    class cSmallBlockAllocator
    {
    public:
        // A free block's first word is the next free block (CD2 reads [m_pNextFreeSmallBlock] and stores it back).
        struct cFreeBlock
        {
            cFreeBlock *m_pNext;
        };
        // CD2 0x8264D988: allocates a new segment for the requested block size.
        static void *AllocSegment(unsigned int nBlockSize, unsigned int nFlags, unsigned int nMemType);
        // CD2 0x824BA8E8, inlined into 0x82536C50: bump the count, then pop the free list when the
        // existing block size is large enough, otherwise request a new segment.
        __forceinline void *AllocSmallBlock(unsigned int nBlockSize)
        {
            ++m_nCountSmallBlocks;
            if (m_pNextFreeSmallBlock == 0 || m_nSmallBlockSize < nBlockSize)
                return AllocSegment(nBlockSize, 0, m_nMemType);
            cFreeBlock *pBlock = m_pNextFreeSmallBlock;
            m_pNextFreeSmallBlock = pBlock->m_pNext;
            return pBlock;
        }
    private:
        unsigned char *m_pPoolMemory;          // 0x0
        cFreeBlock *m_pNextFreeSmallBlock;     // 0x4
        unsigned int m_nMemType;               // 0x8
        unsigned int m_nPoolSize;              // 0xC
        unsigned int m_nSmallBlockSize;        // 0x10
        unsigned int m_nTotalSmallBlocks;      // 0x14
        unsigned int m_nCountSmallBlocks;      // 0x18
        CD2_LAYOUT_CHECKS(cSmallBlockAllocator, CD2_SIZE(cSmallBlockAllocator, 0x1C)
            CD2_OFFSET(cSmallBlockAllocator, m_pNextFreeSmallBlock, 0x4)
            CD2_OFFSET(cSmallBlockAllocator, m_nMemType, 0x8)
            CD2_OFFSET(cSmallBlockAllocator, m_nSmallBlockSize, 0x10)
            CD2_OFFSET(cSmallBlockAllocator, m_nCountSmallBlocks, 0x18))
    };
}

#endif // AI_CSMALLBLOCKALLOCATOR_H
