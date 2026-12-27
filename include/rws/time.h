// RWS game-time access shared by ambient VFX and network spawn points.
// CD2 0x8284C508/0x8284C570 use the stored-time flag at 0x83800FB9,
// stored milliseconds at 0x8377ADD0, and fallback 0x82954E48. Names are ours.
// 0x82954E48 is the XDK's GetTickCount (it returns KeTimeStampBundle->TickCount).
#ifndef RWS_TIME_H
#define RWS_TIME_H

#include <xtl.h>

// STAND-IN, all names ours: the object CD2 0x83800B0C points at. The time functions test the byte at 0xD and then count 33
// milliseconds for a frame instead of 16.
struct tMainLoop
{
    unsigned char m_unmodelled0[0xD];
    bool m_bThirtyHertz;        // 0xD
};
extern tMainLoop *g_pMainLoop;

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
        // CD2 0x8377ADCC, name ours: the frame's stored milliseconds, beside the stored time.
        extern unsigned int g_nStoredDeltaTime;
        // RuffKing's names and signatures; bodies in src/rws/extratime.cpp. The frame's milliseconds (CD2 0x82767190), its
        // seconds (CD2 0x827671D0, 183 callers) and the game time in seconds (CD2 0x82767258; cPulse::Update calls it in
        // RuffKing).
        unsigned int RetDeltaTime();
        float RetDeltaTimeSecs();
        float RetGameTimeSecs();
    }
}

#endif // RWS_TIME_H
