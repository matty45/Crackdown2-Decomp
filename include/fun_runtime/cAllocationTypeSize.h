// Fun_Runtime::cAllocationTypeSize, RuffKing's Fundamental/memory.cpp: how much memory each pool and each type of
// allocation holds, now, at most and on average. Names and layout are RuffKing's; CD2's constructor (expanded in Instance,
// 0x8264D680), Add (0x8264D770) and Subtract (0x82273648) have every member below at its offset. STAND-IN: the members
// after them and the member functions this file does not need are left out.
#ifndef FUN_RUNTIME_CALLOCATIONTYPESIZE_H
#define FUN_RUNTIME_CALLOCATIONTYPESIZE_H

#include "cd2/layout.h"
#include "fun_runtime/Mutex.h"

namespace Fun_Runtime
{
    enum eMemoryPool
    {
        eMemoryPool_DougLea = 0,
        eMemoryPool_ContiguousPhysical,
        eMemoryPool_High,
        eMemoryPool_Count
    };

    class cAllocationTypeSize
    {
        CD2_LAYOUT_CHECKS(cAllocationTypeSize, CD2_OFFSET(cAllocationTypeSize, m_SizeAllocation, 0x38)
            CD2_OFFSET(cAllocationTypeSize, m_SizeMem, 0x50) CD2_OFFSET(cAllocationTypeSize, m_SizeMaxMem, 0x308)
            CD2_OFFSET(cAllocationTypeSize, m_SizeAverageMem, 0x5C0) CD2_OFFSET(cAllocationTypeSize, m_SizeCurrent_XTL, 0x878)
            CD2_OFFSET(cAllocationTypeSize, m_nLastAverage, 0xA58) CD2_OFFSET(cAllocationTypeSize, m_Lock, 0xA68)
            CD2_OFFSET(cAllocationTypeSize, m_Handle, 0xAA0) CD2_SIZE(cAllocationTypeSize, 0xAA8))
    public:
        static cAllocationTypeSize &Instance();
        void Add(eMemoryPool AllocationType, int MemType, unsigned int Size);

        Mutex m_DLHeapLock;
        Mutex m_DLHeapLock2;

    private:
        cAllocationTypeSize();

        unsigned __int64 m_SizeAllocation[eMemoryPool_Count];
        unsigned __int64 m_SizeMem[87];
        unsigned __int64 m_SizeMaxMem[87];
        unsigned __int64 m_SizeAverageMem[87];
        unsigned __int64 m_SizeCurrent_XTL[20];
        unsigned __int64 m_SizeMax_XTL[20];
        unsigned __int64 m_SizeAverage_XTL[20];
        unsigned __int64 m_nLastAverage;
        unsigned __int64 m_nLastDougLeaSample;
        Mutex m_Lock;
        Mutex m_LockAverage;
        DWORD m_Handle; // RuffKing's cPerThread, whose only member this is: the thread's slot
    };
}

#endif
