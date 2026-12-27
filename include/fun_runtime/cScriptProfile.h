// The script profiler: STAND-IN, every name is ours (neither later build has a Lua script system). A Lua call hook counts
// and times each script function between StartScriptProfile and StopScriptProfile, which nest.
#ifndef FUN_RUNTIME_CSCRIPTPROFILE_H
#define FUN_RUNTIME_CSCRIPTPROFILE_H

#include "cd2/layout.h"
#include "fun_runtime/map.h"
#include "lua/lua.h"

namespace Fun_Runtime
{
    void StartScriptProfile();                    // CD2 0x82772A08
    void StopScriptProfile(const wchar_t *szName); // CD2 0x82772AC0
    void StopScriptProfile(const char *szName);    // CD2 0x82772C38

    // One script function's record, 32 bytes, in a map keyed by a hash of its source, name and line (0x82772EB8).
    struct cScriptProfileRecord
    {
        unsigned short m_nCalls;
        const char *m_szSource;
        const char *m_szName;
        int m_nLine;
        unsigned __int64 m_nTotalTicks;
        unsigned __int64 m_nStartTicks; // zero when the function is not running

        CD2_LAYOUT_CHECKS(cScriptProfileRecord,
            CD2_SIZE(cScriptProfileRecord, 0x20)
            CD2_OFFSET(cScriptProfileRecord, m_szSource, 4)
            CD2_OFFSET(cScriptProfileRecord, m_szName, 8)
            CD2_OFFSET(cScriptProfileRecord, m_nLine, 0xC)
            CD2_OFFSET(cScriptProfileRecord, m_nTotalTicks, 0x10)
            CD2_OFFSET(cScriptProfileRecord, m_nStartTicks, 0x18))
    };

    // The profiler's state: one object, below.
    struct cScriptProfile
    {
        typedef std::map<unsigned int, cScriptProfileRecord, std::less<unsigned int>,
                         cAllocator<std::pair<const unsigned int, cScriptProfileRecord> > > tRecords;

        cScriptProfile() : m_nStartTicks(0) {}
        ~cScriptProfile()
        {
            if (m_nDepth)
                StopScriptProfile("NonTerminatedProfile");
        }

        unsigned char m_nDepth;
        tRecords m_mRecords;
        unsigned __int64 m_nStartTicks;
        int m_nOldHookMask;
        int m_nOldHookCount;
        lua_Hook m_pOldHook;

        CD2_LAYOUT_CHECKS(cScriptProfile,
            CD2_SIZE(cScriptProfile, 0x28)
            CD2_OFFSET(cScriptProfile, m_mRecords, 4)
            CD2_OFFSET(cScriptProfile, m_nStartTicks, 0x10)
            CD2_OFFSET(cScriptProfile, m_nOldHookMask, 0x18)
            CD2_OFFSET(cScriptProfile, m_nOldHookCount, 0x1C)
            CD2_OFFSET(cScriptProfile, m_pOldHook, 0x20))
    };

    // CD2 0x83851690 (initializer 0x83001728, destructor 0x83041FA8). A global, not a file's static: c2 compares the two
    // loads of the map's first node in the destructor's erase(begin(), end()) as CD2 does only for an external object.
    extern cScriptProfile g_ScriptProfile;
}

#endif
