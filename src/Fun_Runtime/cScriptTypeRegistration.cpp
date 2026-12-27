// src/Fun_Runtime/cScriptTypeRegistration.cpp
//
// The script types' registry, the readers and writers of script values, and the script profiler. The file name is ours
// (neither later build has a Lua script system). CD2 links this object after ScriptConsole.cpp's: its functions run
// from 0x82771F70 to the next object's first (0x82773AA8), and its initializer run (0x83001418..0x83001728) reads its
// own copy of the global constants (0x832063EC), which PushVec3 (0x82772070) reads too, and ends with the profiler's
// constructor.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order
// (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GDb/log.h"
#include "fun_runtime/allocator_impl.h"
#include "fun_runtime/cScriptEnumRegistration.h"
#include "fun_runtime/cScriptProfile.h"
#include "fun_runtime/cScriptTypeRegistration.h"
#include "fun_runtime/cScriptTypeRegistry.h"
#include "fun_runtime/pointer_list.h"
#include "fun_runtime/script_method.h"
#include "fun_runtime/string.h"
#include "fun_runtime/timers.h"
#include "unknown/cScriptManager.h"
#include "cd2/memory.h"
#include "lua/lua.h"
#include "lua/lauxlib.h"

namespace Fun_Runtime
{
    cScriptTypeRegistry *cScriptTypeRegistry::ms_pInstance;

    cScriptTypeRegistry &cScriptTypeRegistry::RetRegistry()
    {
        if (!ms_pInstance)
            ms_pInstance = new cScriptTypeRegistry;
        return *ms_pInstance;
    }

    int PushVec3(lua_State *L, const Vec3 &vec)
    {
        lua_newtable(L);
        lua_pushliteral(L, "x");
        lua_pushnumber(L, vec.x);
        lua_rawset(L, -3);
        lua_pushliteral(L, "y");
        lua_pushnumber(L, vec.y);
        lua_rawset(L, -3);
        lua_pushliteral(L, "z");
        lua_pushnumber(L, vec.z);
        lua_rawset(L, -3);
        return g_GlobalConstants.CONST_INT_1;
    }

    int PushMtx(lua_State *L, const Mtx &mtx)
    {
        lua_newtable(L);
        lua_pushliteral(L, "vRight");
        PushVec3(L, mtx.GetRight());
        lua_rawset(L, -3);
        lua_pushliteral(L, "vUp");
        PushVec3(L, mtx.GetUp());
        lua_rawset(L, -3);
        lua_pushliteral(L, "vAt");
        PushVec3(L, mtx.GetAt());
        lua_rawset(L, -3);
        lua_pushliteral(L, "vPos");
        PushVec3(L, mtx.GetPos());
        lua_rawset(L, -3);
        return g_GlobalConstants.CONST_INT_1;
    }

    void *ScriptToPointer(lua_State *L, int n)
    {
        switch (lua_type(L, n))
        {
        case LUA_TNIL:
            return 0;
        case LUA_TLIGHTUSERDATA:
            return lua_touserdata(L, n);
        default:
            luaL_argerror(L, n, "Invalid argument type passed from Lua function - expected a pointer to a cInfo");
            return 0;
        }
    }

    AI::cAIEventSubscription *ScriptToSubscription(lua_State *L, int n)
    {
        switch (lua_type(L, n))
        {
        case LUA_TNIL:
            return 0;
        case LUA_TLIGHTUSERDATA:
            return static_cast<AI::cAIEventSubscription *>(lua_touserdata(L, n));
        default:
            luaL_argerror(L, n,
                          "Invalid argument type passed from Lua function - expected a pointer to a cAIEventSubscription");
            return 0;
        }
    }

    float ScriptToComponent(lua_State *L, const char *szKey, int n);
    OldVec3 ScriptToRow(lua_State *L, const char *szKey, int nLength, int n);

    OldVec3 ScriptToOldVec3(lua_State *L, int n)
    {
        float x = ScriptToComponent(L, "x", n);
        float y = ScriptToComponent(L, "y", n);
        float z = ScriptToComponent(L, "z", n);
        return OldVec3(x, y, z);
    }

    Mtx ScriptToMtx(lua_State *L, int n)
    {
        Mtx mtx;
        mtx.SetRight(ScriptToRow(L, "vRight", sizeof("vRight") - 1, n));
        mtx.SetUp(ScriptToRow(L, "vUp", sizeof("vUp") - 1, n));
        mtx.SetAt(ScriptToRow(L, "vAt", sizeof("vAt") - 1, n));
        mtx.SetPos(ScriptToRow(L, "vPos", sizeof("vPos") - 1, n));
        return mtx;
    }

    // The number under a one-letter key of the table at stack index n.
    float ScriptToComponent(lua_State *L, const char *szKey, int n)
    {
        lua_pushlstring(L, szKey, 1);
        lua_gettable(L, n);
        float fValue = lua_tonumber(L, -1);
        lua_pop(L, 1);
        return fValue;
    }

    // The vector table under a key of the table at stack index n.
    OldVec3 ScriptToRow(lua_State *L, const char *szKey, int nLength, int n)
    {
        lua_pushlstring(L, szKey, nLength);
        lua_gettable(L, n);
        int nTable = lua_gettop(L);
        OldVec3 vRow(ScriptToComponent(L, "x", nTable), ScriptToComponent(L, "y", nTable),
                     ScriptToComponent(L, "z", nTable));
        lua_pop(L, 1);
        return vRow;
    }

    cScriptFunctionRegistration::cScriptFunctionRegistration(cScriptMethod *pFunction)
    {
        cScriptTypeRegistry::RetRegistry().m_vFunctions.m_vItems.push_back(pFunction);
    }

    cScriptTypeRegistration::cScriptTypeRegistration(const char *name, const char *parentName)
        : m_pName(name), m_pParentName(parentName)
    {
        cScriptTypeRegistry::RetRegistry().m_vTypes.push_back(this);
    }

    // std::list's destructor: empties the list and frees its head. Defined in this file only, and inline: CD2 expands it
    // for both lists of ~cScriptTypeRegistration, where the other lists' owners call one copy (0x82470DA8) that every
    // other file leaves external (fun_runtime/pointer_list.h).
    template <class T>
    inline cPointerList<T>::~cPointerList()
    {
        clear();
        delete m_pHead;
        m_pHead = 0;
    }

    cScriptTypeRegistration::~cScriptTypeRegistration()
    {
        for (cListNode *pNode = m_lMethods.begin(); pNode != m_lMethods.end(); pNode = pNode->m_pNext)
        {
            cScriptMethod *pMethod = static_cast<cScriptMethod *>(pNode->m_pValue);
            if (pMethod)
                delete pMethod;
        }
        for (cListNode *pNode = m_lStaticMethods.begin(); pNode != m_lStaticMethods.end(); pNode = pNode->m_pNext)
        {
            cScriptMethod *pMethod = static_cast<cScriptMethod *>(pNode->m_pValue);
            if (pMethod)
                delete pMethod;
        }
        m_lMethods.clear();
        m_lStaticMethods.clear();
    }

    cScriptEnumRegistration::cScriptEnumRegistration()
    {
        cScriptTypeRegistry::RetRegistry().m_vEnums.push_back(this);
    }

    cScriptProfile g_ScriptProfile;

    static void ScriptProfileHook(lua_State *L, lua_Debug *pInfo);
    static void ReleaseScriptProfile();

    void StartScriptProfile()
    {
        if (!g_ScriptProfile.m_nDepth)
        {
            lua_State *L = unknown::cScriptManager::GetScriptManager()->RetLuaState();
            g_ScriptProfile.m_pOldHook = lua_gethook(L);
            g_ScriptProfile.m_nOldHookMask = lua_gethookmask(L);
            g_ScriptProfile.m_nOldHookCount = lua_gethookcount(L);
            lua_sethook(L, ScriptProfileHook, g_ScriptProfile.m_nOldHookMask | LUA_MASKCALL | LUA_MASKRET,
                        g_ScriptProfile.m_nOldHookCount);
            g_ScriptProfile.m_mRecords.clear();
            g_ScriptProfile.m_nStartTicks = cTimer::GetTicks();
        }
        ++g_ScriptProfile.m_nDepth;
    }

    void StopScriptProfile(const wchar_t *szName)
    {
        ReleaseScriptProfile();
        if (!g_ScriptProfile.m_nDepth)
        {
            BuildLogfileName(szName, L".txt");
            GDb::LogValues();
            GDb::LogValues();
            unsigned int nCalls = 0;
            cScriptProfile::tRecords::iterator end = g_ScriptProfile.m_mRecords.end();
            for (cScriptProfile::tRecords::iterator it = g_ScriptProfile.m_mRecords.begin(); it != end; ++it)
            {
                const cScriptProfileRecord &record = it->second;
                GDb::LogValues(record.m_nCalls, cTimer::Ticks2Secs(record.m_nTotalTicks) * 1000.0f, record.m_szSource,
                               record.m_nLine, record.m_szName);
                nCalls += record.m_nCalls;
            }
            GDb::LogValues(nCalls);
            GDb::LogValues(cTimer::Ticks2Secs(cTimer::GetTicks() - g_ScriptProfile.m_nStartTicks) * 1000.0f);
            g_ScriptProfile.m_mRecords.clear();
        }
    }

    void StopScriptProfile(const char *szName)
    {
        cString sName(szName);
        StopScriptProfile(sName.c_str());
    }

    // Leaves one level; the last restores the hook that StartScriptProfile replaced.
    static void ReleaseScriptProfile()
    {
        if (!--g_ScriptProfile.m_nDepth)
        {
            lua_sethook(unknown::cScriptManager::GetScriptManager()->RetLuaState(), g_ScriptProfile.m_pOldHook,
                        g_ScriptProfile.m_nOldHookMask, g_ScriptProfile.m_nOldHookCount);
            g_ScriptProfile.m_pOldHook = 0;
            g_ScriptProfile.m_nOldHookMask = 0;
            g_ScriptProfile.m_nOldHookCount = 0;
        }
    }

    static void RecordScriptCall(lua_State *L, lua_Debug *pInfo);

    static void ScriptProfileHook(lua_State *L, lua_Debug *pInfo)
    {
        RecordScriptCall(L, pInfo);
    }

    static unsigned int HashScriptFunction(const lua_Debug *pInfo);

    static void RecordScriptCall(lua_State *L, lua_Debug *pInfo)
    {
        lua_getinfo(unknown::cScriptManager::GetScriptManager()->RetLuaState(), "Sn", pInfo);
        switch (pInfo->event)
        {
        case LUA_HOOKCALL:
            {
                cScriptProfile::tRecords::iterator it = g_ScriptProfile.m_mRecords.find(HashScriptFunction(pInfo));
                if (it != g_ScriptProfile.m_mRecords.end())
                {
                    if (it->second.m_nStartTicks == 0)
                        it->second.m_nStartTicks = cTimer::GetTicks();
                    ++it->second.m_nCalls;
                }
                else
                {
                    cScriptProfileRecord record;
                    record.m_nCalls = 1;
                    record.m_szSource = pInfo->source;
                    record.m_szName = pInfo->name;
                    record.m_nLine = pInfo->linedefined;
                    record.m_nTotalTicks = 0;
                    record.m_nStartTicks = cTimer::GetTicks();
                    g_ScriptProfile.m_mRecords.insert(
                        cScriptProfile::tRecords::value_type(HashScriptFunction(pInfo), record));
                }
            }
            break;
        case LUA_HOOKRET:
            {
                unsigned __int64 nTicks = cTimer::GetTicks();
                cScriptProfile::tRecords::iterator it = g_ScriptProfile.m_mRecords.find(HashScriptFunction(pInfo));
                if (it != g_ScriptProfile.m_mRecords.end() && it->second.m_nStartTicks > 0)
                {
                    it->second.m_nTotalTicks += nTicks - it->second.m_nStartTicks;
                    it->second.m_nStartTicks = 0;
                }
            }
            break;
        }
        if (g_ScriptProfile.m_pOldHook)
            g_ScriptProfile.m_pOldHook(L, pInfo);
    }

    // FNV-1 over the source, the name and the line.
    static unsigned int HashScriptFunction(const lua_Debug *pInfo)
    {
        const unsigned int nPrime = 16777619;
        unsigned int nHash = 2166136261;
        const char *szSource = pInfo->source;
        if (!szSource)
            szSource = "NoSource";
        for (unsigned int c = static_cast<unsigned char>(*szSource); c; c = static_cast<unsigned char>(*++szSource))
            nHash = nHash * nPrime ^ c;
        const char *szName = pInfo->name;
        if (!szName)
            szName = "Anonymous";
        for (unsigned int c = static_cast<unsigned char>(*szName); c; c = static_cast<unsigned char>(*++szName))
            nHash = nHash * nPrime ^ c;
        return nHash * nPrime ^ pInfo->linedefined;
    }
}
