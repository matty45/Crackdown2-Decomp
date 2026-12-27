// The game heap's functions, RuffKing's Fundamental/Memory.h and dlmalloc.h (out of line there, with the source file and
// line). They are defined in Fun_Runtime/memory.cpp and in Doug Lea's allocator (Fun_Runtime/dlmalloc.cpp).
#ifndef FUN_RUNTIME_HEAP_H
#define FUN_RUNTIME_HEAP_H

#include <xtl.h>
#include "cd2/memory.h"
#include "fun_runtime/cAllocationTypeSize.h"

extern "C" void *dlmemalign(size_t alignment, size_t bytes); // CD2 0x8264CF78
extern "C" size_t dlmalloc_usable_size(void *mem);           // CD2 0x8264D4C8

namespace Fun_Runtime
{
    void *FunMalloc_Contiguous(unsigned int nSize, unsigned long Attributes);
    void *FunMalloc_XTL(unsigned int nSize, unsigned long XTLAttributes);

    // CD2's out-of-line copy (0x8264D988) has the whole body: the type of allocation selects the heap, and an alignment of 0
    // means 16. Everywhere the type is a constant CD2 has the calls in place (the streams' buffers, 0x827672B8 and
    // 0x8231E3C8, the text resources, 0x82767080, the containers' allocate, operator new, 0x8264DDA0), hence
    // __forceinline. There the switch folds away, but the compiler still counts its default as rarely run: that is
    // why those places call dlmalloc_usable_size, which it expands where operator new is expanded in a loop. RuffKing's
    // has further parameters (whether to clear, the file and line). The types' names in CD2's numbering are unknown. One
    // variable for both heaps' results: with a return in each branch cSaveStream::Write_Direct numbers two registers the
    // other way round.
    __forceinline void *FunMalloc(unsigned int nSize, unsigned int nAlignment, int MemType)
    {
        void *pMem;
        switch (MemType)
        {
        case 20:
        case 21:
        case 22:
        case 23:
        case 25:
        case 27:
        case 29:
        case 30:
        case 31:
        case 32:
        case 39:
        case 53:
        case 65:
        case 75:
            pMem = FunMalloc_Contiguous(nSize, PAGE_READWRITE);
            break;
        default:
            if (nAlignment == 0)
                nAlignment = 16;
            cAllocationTypeSize::Instance().m_DLHeapLock.Lock();
            pMem = dlmemalign(nAlignment, nSize);
            cAllocationTypeSize::Instance().Add(eMemoryPool_DougLea, 0, dlmalloc_usable_size(pMem));
            cAllocationTypeSize::Instance().m_DLHeapLock.Unlock();
            XMemSet(pMem, 0, nSize);
            break;
        }
        return pMem;
    }
    inline void FunFree(void *pBlock) { XDestroyHeapBlock(pBlock); }
}

#endif
