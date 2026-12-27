// src/Network/NetThrottler.cpp
//
// RuffKing's NetThrottler.obj (Libraries/Shared/Network/NetThrottler.cpp): only the function that cNetworkLODManager.cpp
// needs in its link; the address range and its evidence are in config/splits.txt.

#include "network/NetThrottler.h"

namespace Network
{
    Throttler::Throttler() : m_enabled(true), m_counter(0)
    {
        for (int i = 0; i < 16; ++i)
        {
            m_aNodeInfo[i].bShouldLet = true;
            m_aNodeInfo[i].bRunning15Hz = false;
        }
    }

    Throttler &Throttler::It()
    {
        static Throttler me;
        return me;
    }
}
