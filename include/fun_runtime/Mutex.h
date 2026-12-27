// Fun_Runtime::Mutex, RuffKing's Fundamental/memory.cpp: a critical section. STAND-IN: only what CD2 shows. Its allocation
// statistics hold four of them, 0x1C bytes each, which their constructor initializes one after the other (0x8264D680).
#ifndef FUN_RUNTIME_MUTEX_H
#define FUN_RUNTIME_MUTEX_H

#include <xtl.h>
#include "cd2/layout.h"

namespace Fun_Runtime
{
    class Mutex
    {
        CD2_LAYOUT_CHECKS(Mutex, CD2_SIZE(Mutex, 0x1C))
    public:
        Mutex() { RtlInitializeCriticalSection(&m_Lock); }
        void Lock() { RtlEnterCriticalSection(&m_Lock); }
        void Unlock() { RtlLeaveCriticalSection(&m_Lock); }

    private:
        CRITICAL_SECTION m_Lock;
    };
}

#endif
