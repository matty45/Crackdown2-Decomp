// src/Network/NETWORK_SEND_QUEUE_OPTIONS.cpp
//
// RuffKing's NETWORK_SEND_QUEUE_OPTIONS.obj (Libraries/Shared/Network): the four shared send options. The address range
// and its evidence are in config/splits.txt.

#include "network/NETWORK_SEND_QUEUE_OPTIONS.h"

// CD2's low priority messages time out after 80 milliseconds, the only ones that do.
const NETWORK_SEND_QUEUE_OPTIONS &NETWORK_SEND_QUEUE_OPTIONS::LowPriority()
{
    static const NETWORK_SEND_QUEUE_OPTIONS options(LOW_PRIORITY, 0, 80);
    return options;
}

const NETWORK_SEND_QUEUE_OPTIONS &NETWORK_SEND_QUEUE_OPTIONS::DefaultPriority()
{
    static const NETWORK_SEND_QUEUE_OPTIONS options(AVERAGE_PRIORITY, 0, 0);
    return options;
}

const NETWORK_SEND_QUEUE_OPTIONS &NETWORK_SEND_QUEUE_OPTIONS::HighPriority()
{
    static const NETWORK_SEND_QUEUE_OPTIONS options(HIGH_PRIORITY, 0, 0);
    return options;
}

const NETWORK_SEND_QUEUE_OPTIONS &NETWORK_SEND_QUEUE_OPTIONS::CriticalPriority()
{
    static const NETWORK_SEND_QUEUE_OPTIONS options(CRITICAL_PRIORITY, 0, 0);
    return options;
}
