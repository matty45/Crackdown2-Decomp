// STAND-IN: descriptive name ours. CD2's registrars push a 16-byte descriptor for each static script function into the
// registration's second list (cScriptTypeRegistration::m_lStaticMethods): a one-slot invocation table, the name at +4,
// the registering type's script name at +8 and the function at +0xC (cScriptManager's RegisterMethods, 0x827702B0).
#ifndef FUN_RUNTIME_STATIC_SCRIPT_METHOD_H
#define FUN_RUNTIME_STATIC_SCRIPT_METHOD_H
#include "fun_runtime/script_method.h"
namespace Fun_Runtime
{
    // The descriptor's data, constructed before the typed invoke's table is installed: CD2 materializes the function's
    // address before the table's (cScriptManager's RegisterMethods, 0x827702B0).
    template <class F>
    class cStaticScriptMethodData : public cScriptMethod
    {
    protected:
        cStaticScriptMethodData(const char *name, const char *typeName, F function)
            : cScriptMethod(name), m_pTypeName(typeName), m_pFunction(function) {}
        const char *m_pTypeName;
        F m_pFunction;
        CD2_LAYOUT_CHECKS(cStaticScriptMethodData,
            CD2_SIZE(cStaticScriptMethodData, 0x10)
            CD2_OFFSET(cStaticScriptMethodData, m_pTypeName, 8)
            CD2_OFFSET(cStaticScriptMethodData, m_pFunction, 0xC))
    };

    template <class R>
    class cStaticScriptMethod : public cStaticScriptMethodData<R (*)()>
    {
    public:
        cStaticScriptMethod(const char *name, const char *typeName, R (*function)())
            : cStaticScriptMethodData<R (*)()>(name, typeName, function) {}
        virtual int Invoke(lua_State *);
    };

    // CD2 0x823E2480 (a bool function): calls the function, pushes its result and returns one value; the stack holds
    // no arguments to read.
    template <class R>
    int cStaticScriptMethod<R>::Invoke(lua_State *L)
    {
        return tScriptResult<R>::PushValue(L, this->m_pFunction());
    }

    // Inline, as CreateScriptMethod (member_script_method.h).
    template <class R>
    inline cScriptMethod *CreateStaticScriptMethod(const char *name, const char *typeName, R (*function)())
    {
        return new cStaticScriptMethod<R>(name, typeName, function);
    }

    // One-argument static functions (descriptive name ours): the argument is at stack index 1 (no object). CD2's invoke
    // for a string (0x823E1EA8) loads the function before it reads the argument. Built without the data base above: CD2's
    // initializers (0x830012C8) materialize the table's address before the function's.
    template <class R, class A1>
    class cStaticScriptMethod1;

    template <class A1>
    class cStaticScriptMethod1<void, A1> : public cScriptMethod
    {
    public:
        cStaticScriptMethod1(const char *name, const char *typeName, void (*function)(A1))
            : cScriptMethod(name), m_pTypeName(typeName), m_pFunction(function) {}
        virtual int Invoke(lua_State *);
    private:
        const char *m_pTypeName;
        void (*m_pFunction)(A1);
        CD2_LAYOUT_CHECKS(cStaticScriptMethod1,
            CD2_SIZE(cStaticScriptMethod1, 0x10)
            CD2_OFFSET(cStaticScriptMethod1, m_pTypeName, 8)
            CD2_OFFSET(cStaticScriptMethod1, m_pFunction, 0xC))
    };

    template <class A1>
    int cStaticScriptMethod1<void, A1>::Invoke(lua_State *L)
    {
        void (*function)(A1) = m_pFunction;
        typename tScriptValue<A1>::Type a1;
        tScriptArg<A1>::GetValue(L, 1, a1);
        function(a1);
        return 0;
    }

    template <class R, class A1>
    inline cScriptMethod *CreateStaticScriptMethod(const char *name, const char *typeName, R (*function)(A1))
    {
        return new cStaticScriptMethod1<R, A1>(name, typeName, function);
    }

    // Two-argument static functions (descriptive names ours). The invoke only forwards the function and the Lua state to
    // an out-of-line call helper (CD2's cZoneManager pair: invoke 0x8280BEC0, helper 0x8280BF58), which reads the
    // arguments from stack index 1 (no object) and calls the function.
    template <class R, class A1, class A2> struct tStaticScriptCall2;
    template <class A1, class A2>
    struct tStaticScriptCall2<void, A1, A2>
    {
        static int Call(void (*function)(A1, A2), lua_State *L);
    };

    template <class A1, class A2>
    int tStaticScriptCall2<void, A1, A2>::Call(void (*function)(A1, A2), lua_State *L)
    {
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        tScriptArg<A1>::GetValue(L, 1, a1);
        tScriptArg<A2>::GetValue(L, 2, a2);
        function(a1, a2);
        return 0;
    }

    template <class R, class A1, class A2>
    class cStaticScriptMethod2 : public cStaticScriptMethodData<R (*)(A1, A2)>
    {
    public:
        cStaticScriptMethod2(const char *name, const char *typeName, R (*function)(A1, A2))
            : cStaticScriptMethodData<R (*)(A1, A2)>(name, typeName, function) {}
        virtual int Invoke(lua_State *L) { return tStaticScriptCall2<R, A1, A2>::Call(this->m_pFunction, L); }
    };

    template <class R, class A1, class A2>
    inline cScriptMethod *CreateStaticScriptMethod(const char *name, const char *typeName, R (*function)(A1, A2))
    {
        return new cStaticScriptMethod2<R, A1, A2>(name, typeName, function);
    }
}
#endif
