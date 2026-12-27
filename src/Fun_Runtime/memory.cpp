// Fun_Runtime/memory.cpp: RuffKing's Libraries/Shared/Fundamental/memory.cpp, the game's heap: Doug Lea's allocator (its own
// object, dlmalloc.cpp) under one lock, physical memory, and the statistics of both. CD2's version is simpler than RuffKing's
// (no block headers, file names or limits). Only the functions other files' code needs in the link are written yet.
#include "fun_runtime/heap.h"
#include <new>

namespace Fun_Runtime
{
    static unsigned char pAllocationTypeSizeInstance[sizeof(cAllocationTypeSize)]; // CD2 0x83762F98

    __forceinline cAllocationTypeSize::cAllocationTypeSize() : m_Handle(TlsAlloc())
    {
        for (int i = 0; i < eMemoryPool_Count; ++i)
            m_SizeAllocation[i] = 0;
        for (int i = 0; i < 87; ++i)
        {
            m_SizeMem[i] = 0;
            m_SizeMaxMem[i] = 0;
            m_SizeAverageMem[i] = 0;
        }
        for (int i = 0; i < 20; ++i)
        {
            m_SizeCurrent_XTL[i] = 0;
            m_SizeMax_XTL[i] = 0;
            m_SizeAverage_XTL[i] = 0;
        }
        m_nLastAverage = 0;
    }

    // CD2 0x8264D680.
    cAllocationTypeSize &cAllocationTypeSize::Instance()
    {
        static cAllocationTypeSize *pInstance = new (pAllocationTypeSizeInstance) cAllocationTypeSize;
        return *pInstance;
    }

    // CD2 0x8264D770.
    void cAllocationTypeSize::Add(eMemoryPool AllocationType, int MemType, unsigned int Size)
    {
        m_Lock.Lock();
        m_SizeAllocation[AllocationType] += Size;
        m_SizeMem[MemType] += Size;
        if (m_SizeMem[MemType] > m_SizeMaxMem[MemType])
            m_SizeMaxMem[MemType] = m_SizeMem[MemType];
        m_Lock.Unlock();
    }

    // CD2 0x8264DA90.
    void *FunMalloc_Contiguous(unsigned int nSize, unsigned long Attributes)
    {
        void *pMem = XPhysicalAlloc(nSize, MAXULONG_PTR, 0, Attributes);
        cAllocationTypeSize::Instance().Add(eMemoryPool_ContiguousPhysical, 0, nSize);
        return pMem;
    }

    // RuffKing's cMemoryAttributes_XTL::Alignment, for which CD2 has no class. The heap aligns to 8 at least.
    static inline unsigned int XTLAlignment(const XALLOC_ATTRIBUTES &Attributes)
    {
        switch (Attributes.dwAlignment)
        {
        case XALLOC_ALIGNMENT_DEFAULT:
            return 16;
        case XALLOC_ALIGNMENT_4:
            return 8;
        case XALLOC_ALIGNMENT_8:
            return 8;
        case XALLOC_ALIGNMENT_16:
            return 16;
        }
        return 16;
    }

    // CD2 0x8264DAF0. 79 is the type of everything the XDK's libraries allocate.
    void *FunMalloc_XTL(unsigned int nSize, unsigned long XTLAttributes)
    {
        const XALLOC_ATTRIBUTES &Attributes = reinterpret_cast<const XALLOC_ATTRIBUTES &>(XTLAttributes);
        void *pMem;
        if (Attributes.dwMemoryType == 0)
        {
            unsigned int nAlignment = XTLAlignment(Attributes);
            cAllocationTypeSize::Instance().m_DLHeapLock.Lock();
            pMem = dlmemalign(nAlignment, nSize);
            unsigned int nBlockSize = dlmalloc_usable_size(pMem);
            cAllocationTypeSize::Instance().Add(eMemoryPool_DougLea, 79, nBlockSize);
            cAllocationTypeSize::Instance().m_DLHeapLock.Unlock();
            if (Attributes.dwZeroInitialize)
                XMemSet(pMem, 0, nSize);
        }
        else
        {
            pMem = XMemAllocDefault(nSize, XTLAttributes);
            unsigned int nPhysicalSize = XPhysicalSize(pMem);
            cAllocationTypeSize::Instance().Add(eMemoryPool_ContiguousPhysical, 79, nPhysicalSize);
        }
        return pMem;
    }
}

// CD2 0x8264DDA0.
void *XCreateHeapBlock(unsigned int nSize)
{
    return Fun_Runtime::FunMalloc(nSize, 16, 0);
}

// CD2 0x8264DEF0.
LPVOID WINAPI XMemAlloc(SIZE_T dwSize, DWORD dwAllocAttributes)
{
    return Fun_Runtime::FunMalloc_XTL(dwSize, dwAllocAttributes);
}
