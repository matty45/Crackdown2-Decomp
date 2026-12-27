// Fun_Runtime::cTimer (RuffKing's Fundamental/Timers.h names). CD2's fundamental initialization (0x82641148) stores the
// performance counter's frequency at 0x83800C48 and its reciprocal at 0x83800C44, as a float where RuffKing has a double.
#ifndef FUN_RUNTIME_TIMERS_H
#define FUN_RUNTIME_TIMERS_H

#include <xtl.h>

namespace Fun_Runtime
{
    class cTimer
    {
    public:
        // RuffKing has both out of line; CD2 expands them (the script profiler, 0x82772AC0).
        static unsigned __int64 GetTicks()
        {
            LARGE_INTEGER ticks;
            QueryPerformanceCounter(&ticks);
            return ticks.QuadPart;
        }
        static float Ticks2Secs(unsigned __int64 Ticks) { return static_cast<float>(Ticks) * m_fInvTimerFreq; }

    private:
        static unsigned __int64 m_TimerFreq;
        static float m_fInvTimerFreq;
    };
}

#endif
