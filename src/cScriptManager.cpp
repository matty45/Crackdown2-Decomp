// src/cScriptManager.cpp
//
// Class: cScriptManager (namespace: unknown). The address range and the evidence for it are in config/splits.txt; the class
// is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "unknown/cScriptManager.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/cScriptTypeRegistry.h"
#include "fun_runtime/static_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"

// CD2 0x82456188 (narrow basic_string(const char *)) is the shared out-of-line instantiation, which the constructor calls for
// both search paths.
extern template std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> >::basic_string(
    const char *);

namespace unknown
{
    volatile bool g_bMissionsEnabled = true; // volatile: the setter is unscaffolded, so LTCG would fold the load

    volatile bool g_bRunDirectoryScripts = true; // volatile: the writer is unscaffolded, so LTCG would fold the load

    cScriptManager *cScriptManager::ms_pInstance;

    // Arrays, not literals: CD2 keeps both among the file's constants (0x820E8268, 0x820E8284) and reaches them from one base
    // register, while the constructor's other strings are pooled literals with a load each. The array names are ours.
    static const char s_szMsgScriptManagerBeginPlay[] = "iMsgScriptManagerBeginPlay";
    static const char s_szMsgScriptManagerEndPlay[] = "iMsgScriptManagerEndPlay";

    // CD2 0x82770388.
    cScriptManager::cScriptManager()
        : m_nProfileFrames(0), m_bProfiling(false), m_nLuaInstructionCount(0), m_nGCThreshold(0x1C00),
          m_nGCThresholdStep(0x200), m_pLuaState(0), m_pArchive(0)
    {
        ms_pInstance = this;
        RWS::CEventHandler::RegisterMsg(iMsgScriptManagerBeginPlay, s_szMsgScriptManagerBeginPlay, 0);
        RWS::CEventHandler::RegisterMsg(iMsgScriptManagerEndPlay, s_szMsgScriptManagerEndPlay, 0);
        m_SearchPaths.push_back("");
        m_SearchPaths.push_back("d:\\scripts\\");
        if (g_bRunDirectoryScripts)
        {
            m_Directories.Add("Config\\");
            m_Directories.Add("Fundamental\\");
            m_Directories.Add("Host\\");
            m_Directories.Add("Level\\");
            m_Directories.Add("State\\");
            m_Directories.Add("System\\");
        }
    }

    cScriptManager::~cScriptManager()
    {
        ms_pInstance = 0;
        RWS::CEventHandler::UnRegisterMsg(iMsgScriptManagerBeginPlay);
        RWS::CEventHandler::UnRegisterMsg(iMsgScriptManagerEndPlay);
    }

    const Fun_Runtime::cClass *cScriptManager::ms_pcScriptManagerClass = &cScriptManager::StaticCreateClass();

    const Fun_Runtime::cClass &cScriptManager::RetClass() const
    {
        return *ms_pcScriptManagerClass;
    }

    bool cScriptManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcScriptManagerClass->IsA(c);
    }

    Fun_Runtime::cClass &cScriptManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cScriptManagerClass = new Fun_Runtime::cClass(0x60B, "cScriptManager", 0x430);
        return *cScriptManagerClass;
    }

    static RWS::CClassFactory::CRegistrar cScriptManagerRegistrar(
        "cScriptManager", cScriptManager::MakeNew, 0x430, false);

    // CD2 0x83000E00: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cScriptManagercNonGameBaseInheritRegistrar(
        unknown::cScriptManager::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    const char *cScriptManager::RetClassName() const
    {
        return "cScriptManager";
    }

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cScriptManager> cScriptManagerScriptRegistrar(
        "cScriptManager", "cNonGameBase");

    const Fun_Runtime::cScriptTypeRegistration *cScriptManager::RetScriptTypeRegistration() const
    {
        return &cScriptManagerScriptRegistrar;
    }
}

namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<unknown::cScriptManager>::RegisterMethods()
    {
        m_lStaticMethods.push_back(
            CreateStaticScriptMethod("GetScriptManager", m_pName, &unknown::cScriptManager::GetScriptManager));
        m_lStaticMethods.push_back(
            CreateStaticScriptMethod("RetMissionsEnabled", m_pName, &unknown::cScriptManager::RetMissionsEnabled));
    }
}

namespace unknown
{

    RWS::CAttributeHandler *cScriptManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cScriptManager;
    }

    bool cScriptManager::RetMissionsEnabled()
    {
        return g_bMissionsEnabled;
    }

    void cScriptManager::InstructionHook(lua_State *, lua_Debug *)
    {
        ms_pInstance->m_nLuaInstructionCount += 100;
    }

    void cScriptManager::OpenLuaState()
    {
        m_pLuaState = lua_open();
        m_nGCThreshold = 0x1C00;
        m_nGCThresholdStep = 0x200;

        const luaL_reg libraries[] = {
            {"base", luaopen_base},
            {LUA_TABLIBNAME, luaopen_table},
            {LUA_IOLIBNAME, luaopen_io},
            {LUA_STRLIBNAME, luaopen_string},
            {LUA_MATHLIBNAME, luaopen_math},
            {LUA_DBLIBNAME, luaopen_debug},
            {"loadlib", luaopen_loadlib},
            {0, 0},
        };
        for (const luaL_reg *pLibrary = libraries; pLibrary->func; ++pLibrary)
        {
            pLibrary->func(m_pLuaState);
            lua_settop(m_pLuaState, 0);
        }

        SetLuaPath();
        RunLuaFile("system\\host", sizeof("system\\host") - 1, 0);
        Fun_Runtime::cScriptTypeRegistry::RetRegistry().SetLuaState(m_pLuaState);
        RunLuaFile("system\\core\\main", sizeof("system\\core\\main") - 1, 0);
        lua_setgcthreshold(m_pLuaState, m_nGCThreshold);
        lua_sethook(m_pLuaState, InstructionHook, LUA_MASKCOUNT, 100);
    }

    // Inline: CD2 expands it twice in OpenLuaState (0x827706E0), with nresults 0.
    inline bool cScriptManager::RunLuaFile(const char *name, int length, int nresults)
    {
        lua_pushlstring(m_pLuaState, "require", 7);
        lua_rawget(m_pLuaState, LUA_GLOBALSINDEX);
        lua_pushlstring(m_pLuaState, name, length);
        int result = lua_pcall(ms_pInstance->m_pLuaState, 1, nresults, 0);
        bool ok = 0 == result;
        return ok;
    }
}
