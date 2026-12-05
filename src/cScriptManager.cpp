// src/cScriptManager.cpp
//
// Class: cScriptManager (namespace: unknown). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cScriptManager.cpp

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
#include "lua/lua.h"

namespace unknown
{
    volatile bool g_bMissionsEnabled = true; // volatile: the setter is unscaffolded, so LTCG would fold the load

    cScriptManager *cScriptManager::ms_pInstance;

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

    RWS::CAttributeHandler *cScriptManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cScriptManager;
    }

    bool cScriptManager::RetMissionsEnabled() const
    {
        return g_bMissionsEnabled;
    }

    void cScriptManager::InstructionHook(lua_State *, lua_Debug *)
    {
        ms_pInstance->m_nLuaInstructionCount += 100;
    }

    bool cScriptManager::RunLuaFile(const char *name, int length, int nresults)
    {
        lua_pushlstring(m_pLuaState, "require", 7);
        lua_rawget(m_pLuaState, LUA_GLOBALSINDEX);
        lua_pushlstring(m_pLuaState, name, length);
        int result = lua_pcall(ms_pInstance->m_pLuaState, 1, nresults, 0);
        bool ok = 0 == result;
        return ok;
    }
}
