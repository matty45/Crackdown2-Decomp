// Fun_Runtime::cScriptTypeRegistry: STAND-IN, every name is ours (neither later build has a Lua script system). The
// singleton at 0x8380102C, created on first use by 0x82771FD8 (0xC60 bytes): the script types, the free script
// functions and the enums that register themselves in static constructors, before cScriptManager opens its Lua state.
// Evidence: cScriptTypeRegistration's constructor (0x82772828) appends itself at +0x20, the 56 free-function
// registrations (0x827726D0) append their descriptor at +0x440 and cScriptEnumRegistration's constructor (0x827729A8)
// appends itself at +0x850; cScriptManager stores its lua_State at +0x10 when it opens it (0x827706E0) and clears it
// when it closes it (0x82771138).
#ifndef FUN_RUNTIME_CSCRIPTTYPEREGISTRY_H
#define FUN_RUNTIME_CSCRIPTTYPEREGISTRY_H

#include "cd2/layout.h"
#include "fun_runtime/script_method.h"
#include "fun_runtime/vectorip.h"

namespace Fun_Runtime
{
    class cScriptEnumRegistration;
    class cScriptTypeRegistration;

    // A fixed list that owns its elements: its destructor (0x82772780) deletes each one and empties the list.
    template <class T, unsigned int N>
    class cOwningVectorip
    {
    public:
        virtual ~cOwningVectorip()
        {
            for (T **it = m_vItems.begin(); it != m_vItems.end(); ++it)
            {
                if (*it)
                    delete *it;
            }
            m_vItems.clear();
        }

        cVectorip<T *, N> m_vItems;

        CD2_LAYOUT_CHECKS(cOwningVectorip,
            CD2_OFFSET(cOwningVectorip, m_vItems, 0x10))
    };

    class cScriptTypeRegistry
    {
    public:
        cScriptTypeRegistry() : m_pLuaState(0) {}
        virtual ~cScriptTypeRegistry() { m_pLuaState = 0; }

        // CD2 0x82771FD8.
        static cScriptTypeRegistry &RetRegistry();
        // Inline: cScriptManager reads its state before it calls RetRegistry (0x82770848).
        void SetLuaState(lua_State *pLuaState) { m_pLuaState = pLuaState; }

        lua_State *m_pLuaState;
        cVectorip<cScriptTypeRegistration *, 256> m_vTypes;
        cOwningVectorip<cScriptMethod, 256> m_vFunctions;
        cVectorip<cScriptEnumRegistration *, 256> m_vEnums;

    private:
        static cScriptTypeRegistry *ms_pInstance;

        CD2_LAYOUT_CHECKS(cScriptTypeRegistry,
            CD2_SIZE(cScriptTypeRegistry, 0xC60)
            CD2_OFFSET(cScriptTypeRegistry, m_pLuaState, 0x10)
            CD2_OFFSET(cScriptTypeRegistry, m_vTypes, 0x20)
            CD2_OFFSET(cScriptTypeRegistry, m_vFunctions, 0x430)
            CD2_OFFSET(cScriptTypeRegistry, m_vEnums, 0x850))
    };

    // A free script function's registration: a static object of one byte whose constructor hands the function's
    // descriptor to the registry (CD2 0x827726D0, called by 56 initializers).
    class cScriptFunctionRegistration
    {
    public:
        explicit cScriptFunctionRegistration(cScriptMethod *pFunction);
    };
}

#endif
