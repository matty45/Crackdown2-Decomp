// Script registrar source ownership: CD2 initializer 0x83000A00 names cScriptHost,
// and cleanup 0x83041F30 destroys the same descriptor. Shared interface names are ours.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/scripthost.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/script_method.h"
#include "fun_runtime/cScriptTypeRegistration.h"
#include "unknown/cScriptManager.h"
#include "cd2/memory.h"
#include "lua/lua.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/string.h"
#include "AI/cAIEventManager.h"
#include "AI/cCustomEvent.h"
#include "AI/EstimatedTaskTimes.h"
#include "Kaim/CTimeManager.h"
#include <stdarg.h>
#include <string.h>

namespace Fun_Runtime
{
    Vec3 cScriptHost::RetPosition() const
    {
        return RetScriptPosition();
    }

    static Fun_Runtime::cScriptTypeRegistrar<cScriptHost> cScriptHostScriptRegistrar(
        "cScriptHost", "Host");

    Fun_Runtime::cClass &cScriptHost::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x3F1, "cScriptHost", 0x1C);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cScriptHost::ms_pcScriptHostClass = &cScriptHost::StaticCreateClass();

    template <> void cScriptTypeRegistrar<cScriptHost>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("Subscribe", &cScriptHost::Subscribe));
        m_lMethods.push_back(CreateScriptMethod("SubscribeWithID", &cScriptHost::SubscribeWithID));
        m_lMethods.push_back(CreateScriptMethod("SubscribeImmediate", &cScriptHost::SubscribeImmediate));
        m_lMethods.push_back(CreateScriptMethod("Unsubscribe", &cScriptHost::Unsubscribe));
        m_lMethods.push_back(CreateScriptMethod("NotifyCustomEvent", &cScriptHost::NotifyCustomEvent));
        m_lMethods.push_back(CreateConstScriptMethod("RetName", &cScriptHost::RetName));
        m_lMethods.push_back(CreateConstScriptMethod("RetPosition", &cScriptHost::RetPosition));
        m_lMethods.push_back(CreateScriptMethod("TerminateScript", &cScriptHost::TerminateScript));
    }

    // Inline: CD2 expands it in the destructor, and in cNonGameBase::Term.
    inline void cScriptHost::TerminateScript()
    {
        unknown::cScriptManager *pManager = unknown::cScriptManager::GetScriptManager();
        if (pManager && pManager->RetLuaState())
            RemoveFromInstanceTable(pManager->RetLuaState());
    }

    cScriptHost::~cScriptHost()
    {
        TerminateScript();
    }

    void cScriptHost::Notify(AI::cAIEvent *)
    {
        Kaim::CTimeManager::GetInstance().RunEstimatedTaskCallBack(
            AI::g_fEstimatedTaskTimes[AI::kEstimatedTask_EventNotify]);
    }

    AI::cAIEventSubscription *cScriptHost::Subscribe(int nEventId, cScriptHost *pSourceFilter, unsigned int nUserData)
    {
        return AI::cAIEventManager::ms_pEventManager->Subscribe(this, nEventId, pSourceFilter, nUserData);
    }

    AI::cAIEventSubscription *cScriptHost::SubscribeWithID(int nEventId, cScriptHost *pSourceFilter, cScriptID ID)
    {
        return AI::cAIEventManager::ms_pEventManager->Subscribe(this, nEventId, pSourceFilter, ID.m_nID);
    }

    AI::cAIEventSubscription *cScriptHost::SubscribeImmediate(
        int nEventId, cScriptHost *pSourceFilter, unsigned int nUserData)
    {
        return AI::cAIEventManager::ms_pEventManager->SubscribeImmediate(this, nEventId, pSourceFilter, nUserData);
    }

    AI::cAIEventSubscription *cScriptHost::Unsubscribe(AI::cAIEventSubscription *pSubscription)
    {
        return AI::cAIEventManager::ms_pEventManager->Unsubscribe(pSubscription);
    }

    cScriptHost *cScriptHost::NotifyCustomEvent(unsigned int nCustomEvent)
    {
        AI::cAIEventManager *pManager = AI::cAIEventManager::ms_pEventManager;
        AI::cCustomEvent *pEvent =
            static_cast<AI::cCustomEvent *>(pManager->AllocEventBlock(sizeof(AI::cCustomEvent)));
        if (pEvent)
            new (pEvent) AI::cCustomEvent(this, nCustomEvent);
        pManager->AddEvent(pEvent);
        return pEvent;
    }

    cString cScriptHost::RetDebugString()
    {
        cString debugString;
        CallScriptMethod("RetDebugString", ":S", &debugString);
        return debugString;
    }

    // CD2 0x8276F3A0: a null host, or one whose type has no Lua constructor, is pushed as nil.
    void PushScriptHost(lua_State *L, cScriptHost *pHost)
    {
        lua_gettop(L);
        if (!pHost || !pHost->PushInstance(L))
            lua_pushnil(L);
    }

    bool cScriptHost::PushInstance(lua_State *L)
    {
        if (m_bHasInstance)
        {
            lua_gettop(L);
            lua_pushliteral(L, "InstanceTable");
            lua_rawget(L, LUA_GLOBALSINDEX);
            lua_pushlightuserdata(L, this);
            lua_gettable(L, -2);
            lua_replace(L, -2);
            return lua_type(L, -1) != LUA_TNIL;
        }
        return CreateInstance(L);
    }

    bool cScriptHost::CreateInstance(lua_State *L)
    {
        lua_gettop(L);
        lua_pushliteral(L, "InstanceTable");
        lua_rawget(L, LUA_GLOBALSINDEX);
        if (lua_type(L, -1) == LUA_TNIL)
        {
            lua_pop(L, 1);
            lua_newtable(L);
            lua_pushliteral(L, "InstanceTable");
            lua_insert(L, -2);
            lua_rawset(L, LUA_GLOBALSINDEX);
            lua_pushliteral(L, "InstanceTable");
            lua_rawget(L, LUA_GLOBALSINDEX);
        }
        *static_cast<cScriptHost **>(lua_newuserdata(L, sizeof(cScriptHost *))) = this;
        const cScriptTypeRegistration *pRegistration = RetScriptTypeRegistration();
        lua_pushliteral(L, "Create");
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_pushstring(L, pRegistration->RetName());
        lua_gettable(L, LUA_GLOBALSINDEX);
        if (lua_type(L, -1) != LUA_TNIL)
        {
            lua_newtable(L);
            lua_pcall(unknown::cScriptManager::GetScriptManager()->RetLuaState(), 2, 1, 0);
            lua_newtable(L);
            lua_pushliteral(L, "__index");
            lua_pushvalue(L, -3);
            lua_rawset(L, -3);
            lua_pushliteral(L, "__newindex");
            lua_pushvalue(L, -3);
            lua_rawset(L, -3);
            lua_setmetatable(L, -3);
            lua_pop(L, 1);
            lua_pushlightuserdata(L, this);
            lua_pushvalue(L, -2);
            lua_rawset(L, -4);
            lua_replace(L, -2);
            m_bHasInstance = true;
            return true;
        }
        lua_pop(L, 4);
        return false;
    }

    void cScriptHost::RemoveFromInstanceTable(lua_State *L)
    {
        if (m_bHasInstance)
        {
            lua_gettop(L);
            lua_pushliteral(L, "InstanceTable");
            lua_rawget(L, LUA_GLOBALSINDEX);
            lua_pushlightuserdata(L, this);
            lua_rawget(L, -2);
            lua_pushliteral(L, "Terminate");
            lua_gettable(L, -2);
            lua_pushvalue(L, -2);
            if (lua_pcall(unknown::cScriptManager::GetScriptManager()->RetLuaState(), 1, 0, 0) != 0)
                lua_pop(L, 1);
            cScriptHost **ppHost = static_cast<cScriptHost **>(lua_touserdata(L, -1));
            if (ppHost)
                *ppHost = 0;
            lua_pushlightuserdata(L, this);
            lua_pushnil(L);
            lua_rawset(L, -4);
            lua_pop(L, 2);
            m_bHasInstance = false;
        }
    }

    bool cScriptHost::RunScriptFile(const char *pFileName, const char *pFormat, ...)
    {
        bool bSucceeded = false;
        if (pFileName && *pFileName)
        {
            unknown::cScriptManager *pManager = unknown::cScriptManager::GetScriptManager();
            lua_State *L = pManager->RetLuaState();
            lua_gettop(L);
            if (pManager->RunLuaFile(pFileName, strlen(pFileName), 1))
            {
                if (PushInstance(L))
                {
                    va_list args;
                    va_start(args, pFormat);
                    bSucceeded = CallPushedFunction(pFormat, args);
                }
                else
                {
                    lua_pop(L, 1);
                }
            }
        }
        return bSucceeded;
    }

    bool cScriptHost::CallScriptMethod(const char *pMethodName, const char *pFormat, ...)
    {
        lua_State *L = unknown::cScriptManager::GetScriptManager()->RetLuaState();
        lua_gettop(L);
        bool bSucceeded = false;
        if (PushInstance(L))
        {
            lua_pushstring(L, pMethodName);
            lua_gettable(L, -2);
            lua_insert(L, -2);
            va_list args;
            va_start(args, pFormat);
            bSucceeded = CallPushedFunction(pFormat, args);
        }
        return bSucceeded;
    }

    // The format's letters give each argument's type; every argument is a pointer to the value.
    bool cScriptHost::CallPushedFunction(const char *pFormat, va_list args)
    {
        lua_State *L = unknown::cScriptManager::GetScriptManager()->RetLuaState();
        bool bSucceeded = false;
        bool bResults = false;
        int nArguments = 0;
        const char *pLetter = pFormat;
        while (*pLetter && !bResults)
        {
            switch (*pLetter)
            {
            case 'b':
                lua_pushboolean(L, *va_arg(args, bool *));
                ++nArguments;
                break;
            case 'f':
                lua_pushnumber(L, *va_arg(args, float *));
                ++nArguments;
                break;
            case 'i':
                lua_pushnumber(L, static_cast<float>(*va_arg(args, int *)));
                ++nArguments;
                break;
            case 'n':
                lua_pushnumber(L, static_cast<float>(*va_arg(args, unsigned int *)));
                ++nArguments;
                break;
            case 's':
                lua_pushstring(L, *va_arg(args, const char **));
                ++nArguments;
                break;
            case 'S':
                lua_pushstring(L, va_arg(args, cString *)->c_strc().c_str());
                ++nArguments;
                break;
            case 'v':
                PushVec3(L, *va_arg(args, Vec3 *));
                ++nArguments;
                break;
            case 'p':
                PushScriptHost(L, *va_arg(args, cScriptHost **));
                ++nArguments;
                break;
            case ':':
                bResults = true;
                break;
            }
            ++pLetter;
        }

        if (lua_pcall(unknown::cScriptManager::GetScriptManager()->RetLuaState(), nArguments + 1, strlen(pLetter), 0)
            == 0)
        {
            while (*pLetter)
            {
                switch (*pLetter)
                {
                case 'b':
                    *va_arg(args, bool *) = lua_toboolean(L, -1) != 0;
                    break;
                case 'f':
                    *va_arg(args, float *) = lua_tonumber(L, -1);
                    break;
                case 'i':
                    *va_arg(args, int *) = static_cast<int>(lua_tonumber(L, -1));
                    break;
                case 'n':
                    *va_arg(args, unsigned int *) = static_cast<unsigned int>(lua_tonumber(L, -1));
                    break;
                case 'S':
                    *va_arg(args, cString *) = cString(lua_tostring(L, -1));
                    break;
                case 'p':
                    {
                        cScriptHost **ppResult = va_arg(args, cScriptHost **);
                        cScriptHost **ppHost = static_cast<cScriptHost **>(lua_touserdata(L, -1));
                        if (ppHost)
                            *ppResult = *ppHost;
                        else
                            *ppResult = 0;
                    }
                    break;
                }
                lua_pop(L, 1);
                ++pLetter;
            }
            bSucceeded = true;
        }
        else
        {
            lua_pop(L, 1);
        }
        return bSucceeded;
    }
}
