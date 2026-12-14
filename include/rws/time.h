// RWS game-time access shared by ambient VFX and network spawn points.
// CD2 0x8284C508/0x8284C570 use the stored-time flag at 0x83800FB9,
// stored milliseconds at 0x8377ADD0, and fallback 0x82954E48. Names are ours.
// 0x82954E48 is the XDK's GetTickCount (it returns KeTimeStampBundle->TickCount).
#ifndef RWS_TIME_H
#define RWS_TIME_H

#include <xtl.h>

namespace RWS
{
    namespace Time
    {
        extern unsigned char g_bUseStoredTime;
        extern unsigned int g_nStoredTime;
        inline unsigned int RetGameTime() { return g_bUseStoredTime ? g_nStoredTime : GetTickCount(); }
        // RuffKing's gftime.cpp (0x8289B4E8, 0x8289B520): GetTime returns GetTickCount(), GetTime_msec returns
        // GetTime(). RuffKing has them out of line; CD2 keeps no copy of either and calls GetTickCount at all 359 of its
        // call sites, so its build expanded both everywhere, which inline definitions reproduce.
        inline unsigned int GetTime() { return GetTickCount(); }
        inline unsigned int GetTime_msec() { return GetTime(); }
        // RuffKing's name and signature (RWS::Time::RetDeltaTimeSecs); CD2 0x827671D0, 183 callers.
        float RetDeltaTimeSecs();
        // RuffKing's name and signature (cPulse::Update calls it there); CD2 0x82767258.
        float RetGameTimeSecs();
    }
}

#endif // RWS_TIME_H
