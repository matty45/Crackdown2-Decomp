// rws/extratime.cpp: RuffKing's Libraries/Shared/RWStudio/game_framework/source/framework/toolkits/time/extratime.cpp.
// CD2's object is one or two versions older: it takes the frame's time from the main loop.
#include "rws/time.h"
#include "fun_runtime/class.h"

namespace RWS
{
    namespace Time
    {
        // CD2 0x82767190.
        unsigned int RetDeltaTime()
        {
            if (g_pMainLoop->m_bThirtyHertz)
                return 33;
            return g_bUseStoredTime ? g_nStoredDeltaTime : 16;
        }

        // CD2 0x827671D0: a whole frame's time is one second over the frame rate, not the milliseconds above.
        float RetDeltaTimeSecs()
        {
            if (g_pMainLoop->m_bThirtyHertz)
                return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1 / 30.0f;
            if (g_bUseStoredTime)
                return g_nStoredDeltaTime * 0.001f;
            return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1 / 60.0f;
        }

        // CD2 0x82767258.
        float RetGameTimeSecs()
        {
            return RetGameTime() * 0.001f;
        }
    }
}
