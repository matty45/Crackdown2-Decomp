// hkMonitorStream: Havok's timer stream (common/hkbase/monitor/hkmonitorstream.h). RuffKing's and Burn's names and
// layout: m_ptr holds the calling thread's begin, end, capacity - 16 and capacity. CD2 expands the timer macros in every
// function that uses them: a command at the end of the stream gets a string that starts with "Tt" (0x82132CC0,
// "TtcRayCast::CastRayObject") or "Et" (0x821149E0), the time base register and the performance counter's high word.
#ifndef HAVOK_HKMONITORSTREAM_H
#define HAVOK_HKMONITORSTREAM_H

#include <ppcintrinsics.h>
#include "cd2/layout.h"
#include "Havok/hkBool.h"

// RuffKing's name (unsigned long there; typed as what it points at here). CD2 0x83083B68.
extern const unsigned __int64 *g_hkXbox360PerfSampleRegAddr;

class hkMonitorStream
{
public:
    static char *&end() { return m_ptr[1]; }
    static char *&capacityMinus16() { return m_ptr[2]; }
    static hkBool memoryAvailable() { return end() < capacityMinus16(); }

    struct Command
    {
        const char *m_commandAndMonitor; // 0x0
    };

    struct TimerCommand : public Command
    {
        unsigned int m_time0; // 0x4
        unsigned int m_time1; // 0x8

        void setTime()
        {
            m_time0 = (unsigned int)__mftb();
            m_time1 = (unsigned int)(*g_hkXbox360PerfSampleRegAddr >> 32);
        }

        CD2_LAYOUT_CHECKS(TimerCommand,
            CD2_SIZE(TimerCommand, 0xC)
            CD2_OFFSET(TimerCommand, m_time0, 0x4)
            CD2_OFFSET(TimerCommand, m_time1, 0x8))
    };

private:
    static __declspec(thread) char *m_ptr[4];
};

// Havok's macros. The object parameter is unused in Havok's own headers too.
#define HK_TIMER_COMMAND(COMMAND)                                                                                       \
    if (hkMonitorStream::memoryAvailable())                                                                             \
    {                                                                                                                   \
        hkMonitorStream::TimerCommand *h = reinterpret_cast<hkMonitorStream::TimerCommand *>(hkMonitorStream::end());   \
        h->m_commandAndMonitor = COMMAND;                                                                               \
        h->setTime();                                                                                                   \
        hkMonitorStream::end() = reinterpret_cast<char *>(h + 1);                                                       \
    }
#define HK_TIMER_BEGIN(NAME, OBJECT) HK_TIMER_COMMAND("Tt" NAME)
#define HK_TIMER_END() HK_TIMER_COMMAND("Et")

#endif // HAVOK_HKMONITORSTREAM_H
