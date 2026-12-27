// Fun_Runtime/dlmalloc.cpp: Doug Lea's allocator (public domain, version 2.8.3), which RuffKing builds from
// Libraries/Shared/Fundamental/dlmalloc.cpp. Only the function that other files' code needs in the link is written yet.
#include "fun_runtime/heap.h"

namespace
{
    // What the allocator keeps in front of each block it hands out (its malloc_chunk's first two fields; the names are
    // Doug Lea's). The size is a multiple of 8, so its low bits are flags.
    struct malloc_chunk
    {
        size_t prev_foot;
        size_t head;
    };

    const size_t PINUSE_BIT = 1;
    const size_t CINUSE_BIT = 2;
    const size_t INUSE_BITS = PINUSE_BIT | CINUSE_BIT;
    const size_t IS_MMAPPED_BIT = 1;
    const size_t CHUNK_OVERHEAD = sizeof(size_t);
    const size_t MMAP_CHUNK_OVERHEAD = 2 * sizeof(size_t);
}

// CD2 0x8264D4C8.
extern "C" size_t dlmalloc_usable_size(void *mem)
{
    if (mem)
    {
        const malloc_chunk *p = static_cast<const malloc_chunk *>(mem) - 1;
        if (p->head & CINUSE_BIT)
        {
            // The original's macros is_mmapped and overhead_for.
            return (p->head & ~INUSE_BITS) -
                (!(p->head & PINUSE_BIT) && (p->prev_foot & IS_MMAPPED_BIT) ? MMAP_CHUNK_OVERHEAD : CHUNK_OVERHEAD);
        }
    }
    return 0;
}
