// RuffKing's NETWORK_SEND_QUEUE_OPTIONS (Network/NETWORK_SEND_QUEUE_OPTIONS.h): the XRNM send options of a message, and
// the four shared ones, CD2 0x8282DFC0 to 0x8282E0B0.
#ifndef CD2_NETWORK_NETWORK_SEND_QUEUE_OPTIONS_H
#define CD2_NETWORK_NETWORK_SEND_QUEUE_OPTIONS_H

#include <xtl.h>
#include <xrnm.h>
#include "cd2/layout.h"

struct NETWORK_SEND_QUEUE_OPTIONS
{
    // RuffKing's names and values.
    enum PriorityValues
    {
        LOW_PRIORITY = 0,
        AVERAGE_PRIORITY = 7,
        ABOVE_AVERAGE_PRIORITY = 10,
        HIGH_PRIORITY = 14,
        CRITICAL_PRIORITY = 15,
    };

    NETWORK_SEND_QUEUE_OPTIONS(const unsigned long priority, const unsigned long cancelValue, const unsigned long timeout)
    {
        m_options.dwPriority = priority;
        m_options.dwCancelValue = cancelValue;
        m_options.dwTimeout = timeout;
    }

    static const NETWORK_SEND_QUEUE_OPTIONS &LowPriority();
    static const NETWORK_SEND_QUEUE_OPTIONS &DefaultPriority();
    static const NETWORK_SEND_QUEUE_OPTIONS &HighPriority();
    static const NETWORK_SEND_QUEUE_OPTIONS &CriticalPriority();

private:
    XRNM_SEND_QUEUE_OPTIONS m_options;                  // 0x0

    CD2_LAYOUT_CHECKS(NETWORK_SEND_QUEUE_OPTIONS, CD2_SIZE(NETWORK_SEND_QUEUE_OPTIONS, 0xC))
};

#endif // CD2_NETWORK_NETWORK_SEND_QUEUE_OPTIONS_H
