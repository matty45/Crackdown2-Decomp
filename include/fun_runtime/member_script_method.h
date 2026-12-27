// STAND-IN: descriptive mutable-member descriptor name is ours. CD2's bool
// factory 0x8273D230 is shared by const and mutable no-argument member methods.
// Both carry the borrowed name at +4 and a native eight-byte member pointer +8.
#ifndef FUN_RUNTIME_MEMBER_SCRIPT_METHOD_H
#define FUN_RUNTIME_MEMBER_SCRIPT_METHOD_H
#include "fun_runtime/script_method.h"
#include "fun_runtime/scripthost.h"
#include "fun_runtime/class.h"
namespace Fun_Runtime
{
    template <class C, class R>
    class cMemberScriptMethod : public cScriptMethod
    {
    public:
        cMemberScriptMethod(const char *name, R (C::*method)())
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        R (C::*m_pMethod)();
        CD2_LAYOUT_CHECKS(cMemberScriptMethod,
            CD2_SIZE(cMemberScriptMethod, 0x10)
            CD2_OFFSET(cMemberScriptMethod, m_pMethod, 8))
    };

    // CD2's invoke (e.g. 0x82745018 for a bool result): the Lua userdata at index 1 holds the object's script-host
    // pointer, the method runs on the class that embeds it, and the result is pushed as one value.
    template <class C, class R>
    int cMemberScriptMethod<C, R>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        R (C::*pMethod)() = m_pMethod;
        return tScriptResult<R>::PushValue(L, (pObject->*pMethod)());
    }

    // A void method has no result to push (CD2 0x8273F9A0 returns the literal 0).
    template <class C>
    class cMemberScriptMethod<C, void> : public cScriptMethod
    {
    public:
        cMemberScriptMethod(const char *name, void (C::*method)())
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *L)
        {
            cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
            C *pObject = static_cast<C *>(pHost);
            void (C::*pMethod)() = m_pMethod;
            (pObject->*pMethod)();
            return 0;
        }
    private:
        void (C::*m_pMethod)();
        CD2_LAYOUT_CHECKS(cMemberScriptMethod,
            CD2_SIZE(cMemberScriptMethod, 0x10)
            CD2_OFFSET(cMemberScriptMethod, m_pMethod, 8))
    };

    // One-argument methods (descriptive name ours): the object is found as for the others, the member pointer is copied
    // before the argument is read from Lua stack index 2, and a void method returns the literal 0 (CD2 0x82609358).
    template <class C, class R, class A1>
    class cMemberScriptMethod1 : public cScriptMethod
    {
    public:
        cMemberScriptMethod1(const char *name, R (C::*method)(A1))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        R (C::*m_pMethod)(A1);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod1,
            CD2_SIZE(cMemberScriptMethod1, 0x10)
            CD2_OFFSET(cMemberScriptMethod1, m_pMethod, 8))
    };

    // A result is pushed and one value returned, as for the argument-less invoke.
    template <class C, class R, class A1>
    int cMemberScriptMethod1<C, R, A1>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        R (C::*pMethod)(A1) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        tScriptArg<A1>::GetValue(L, 2, a1);
        return tScriptResult<R>::PushValue(L, (pObject->*pMethod)(a1));
    }

    template <class C, class A1>
    class cMemberScriptMethod1<C, void, A1> : public cScriptMethod
    {
    public:
        cMemberScriptMethod1(const char *name, void (C::*method)(A1))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        void (C::*m_pMethod)(A1);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod1,
            CD2_SIZE(cMemberScriptMethod1, 0x10)
            CD2_OFFSET(cMemberScriptMethod1, m_pMethod, 8))
    };

    template <class C, class A1>
    int cMemberScriptMethod1<C, void, A1>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        void (C::*pMethod)(A1) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        tScriptArg<A1>::GetValue(L, 2, a1);
        (pObject->*pMethod)(a1);
        return 0;
    }

    // A matrix is read in a function of its own, which takes the object, the member pointer and the Lua state (invoke
    // 0x82654378, call 0x82654450), as six arguments and more are below; the name is ours.
    template <class C>
    class cMemberScriptMethod1<C, void, Mtx> : public cScriptMethod
    {
    public:
        cMemberScriptMethod1(const char *name, void (C::*method)(Mtx))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
        static int Call(C *pObject, void (C::*pMethod)(Mtx), lua_State *L);
    private:
        void (C::*m_pMethod)(Mtx);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod1,
            CD2_SIZE(cMemberScriptMethod1, 0x10)
            CD2_OFFSET(cMemberScriptMethod1, m_pMethod, 8))
    };

    template <class C>
    int cMemberScriptMethod1<C, void, Mtx>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        return Call(static_cast<C *>(pHost), m_pMethod, L);
    }

    template <class C>
    int cMemberScriptMethod1<C, void, Mtx>::Call(C *pObject, void (C::*pMethod)(Mtx), lua_State *L)
    {
        Mtx a1;
        tScriptArg<Mtx>::GetValue(L, 2, a1);
        (pObject->*pMethod)(a1);
        return 0;
    }

    // Two arguments and more: each is read into a local in order (cCharacterEntityIF's two-flag invoke 0x823FB368
    // finishes the second flag's conversion after loading the member pointer), then the method is called.
    template <class C, class R, class A1, class A2>
    class cMemberScriptMethod2 : public cScriptMethod
    {
    public:
        cMemberScriptMethod2(const char *name, R (C::*method)(A1, A2))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        R (C::*m_pMethod)(A1, A2);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod2,
            CD2_SIZE(cMemberScriptMethod2, 0x10)
            CD2_OFFSET(cMemberScriptMethod2, m_pMethod, 8))
    };

    template <class C, class R, class A1, class A2>
    int cMemberScriptMethod2<C, R, A1, A2>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        R (C::*pMethod)(A1, A2) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        return tScriptResult<R>::PushValue(L, (pObject->*pMethod)(a1, a2));
    }

    template <class C, class A1, class A2>
    class cMemberScriptMethod2<C, void, A1, A2> : public cScriptMethod
    {
    public:
        cMemberScriptMethod2(const char *name, void (C::*method)(A1, A2))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        void (C::*m_pMethod)(A1, A2);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod2,
            CD2_SIZE(cMemberScriptMethod2, 0x10)
            CD2_OFFSET(cMemberScriptMethod2, m_pMethod, 8))
    };

    template <class C, class A1, class A2>
    int cMemberScriptMethod2<C, void, A1, A2>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        void (C::*pMethod)(A1, A2) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        (pObject->*pMethod)(a1, a2);
        return 0;
    }

    // A vector result with a vector argument: CD2 reads the arguments in a function of its own, as for a matrix above
    // (cVehicle's RetGetClearPosition: invoke 0x826DF518, call 0x826DF578).
    template <class C, class A2>
    class cMemberScriptMethod2<C, Vec3, OldVec3, A2> : public cScriptMethod
    {
    public:
        cMemberScriptMethod2(const char *name, Vec3 (C::*method)(OldVec3, A2))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
        static int Call(C *pObject, Vec3 (C::*pMethod)(OldVec3, A2), lua_State *L);
    private:
        Vec3 (C::*m_pMethod)(OldVec3, A2);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod2,
            CD2_SIZE(cMemberScriptMethod2, 0x10)
            CD2_OFFSET(cMemberScriptMethod2, m_pMethod, 8))
    };

    template <class C, class A2>
    int cMemberScriptMethod2<C, Vec3, OldVec3, A2>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        return Call(static_cast<C *>(pHost), m_pMethod, L);
    }

    template <class C, class A2>
    int cMemberScriptMethod2<C, Vec3, OldVec3, A2>::Call(C *pObject, Vec3 (C::*pMethod)(OldVec3, A2), lua_State *L)
    {
        OldVec3 a1;
        typename tScriptValue<A2>::Type a2;
        tScriptArg<OldVec3>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        return tScriptResult<Vec3>::PushValue(L, (pObject->*pMethod)(a1, a2));
    }

    // Three-argument methods (cCharacterEntityIF's ProtectPosition invoke 0x823FB9B0; cScriptHost's Subscribe,
    // 0x8276FDC0, has a result).
    template <class C, class R, class A1, class A2, class A3>
    class cMemberScriptMethod3 : public cScriptMethod
    {
    public:
        cMemberScriptMethod3(const char *name, R (C::*method)(A1, A2, A3))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        R (C::*m_pMethod)(A1, A2, A3);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod3,
            CD2_SIZE(cMemberScriptMethod3, 0x10)
            CD2_OFFSET(cMemberScriptMethod3, m_pMethod, 8))
    };

    template <class C, class R, class A1, class A2, class A3>
    int cMemberScriptMethod3<C, R, A1, A2, A3>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        R (C::*pMethod)(A1, A2, A3) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        return tScriptResult<R>::PushValue(L, (pObject->*pMethod)(a1, a2, a3));
    }

    template <class C, class A1, class A2, class A3>
    class cMemberScriptMethod3<C, void, A1, A2, A3> : public cScriptMethod
    {
    public:
        cMemberScriptMethod3(const char *name, void (C::*method)(A1, A2, A3))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        void (C::*m_pMethod)(A1, A2, A3);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod3,
            CD2_SIZE(cMemberScriptMethod3, 0x10)
            CD2_OFFSET(cMemberScriptMethod3, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3>
    int cMemberScriptMethod3<C, void, A1, A2, A3>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        void (C::*pMethod)(A1, A2, A3) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        (pObject->*pMethod)(a1, a2, a3);
        return 0;
    }

    // Four-argument methods (cPopulationZone's SetupCivVehicle invoke 0x8280CCD8).
    template <class C, class R, class A1, class A2, class A3, class A4>
    class cMemberScriptMethod4 : public cScriptMethod
    {
    public:
        cMemberScriptMethod4(const char *name, R (C::*method)(A1, A2, A3, A4))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        R (C::*m_pMethod)(A1, A2, A3, A4);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod4,
            CD2_SIZE(cMemberScriptMethod4, 0x10)
            CD2_OFFSET(cMemberScriptMethod4, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3, class A4>
    class cMemberScriptMethod4<C, void, A1, A2, A3, A4> : public cScriptMethod
    {
    public:
        cMemberScriptMethod4(const char *name, void (C::*method)(A1, A2, A3, A4))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        void (C::*m_pMethod)(A1, A2, A3, A4);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod4,
            CD2_SIZE(cMemberScriptMethod4, 0x10)
            CD2_OFFSET(cMemberScriptMethod4, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3, class A4>
    int cMemberScriptMethod4<C, void, A1, A2, A3, A4>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        void (C::*pMethod)(A1, A2, A3, A4) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        typename tScriptValue<A4>::Type a4;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        tScriptArg<A4>::GetValue(L, 5, a4);
        (pObject->*pMethod)(a1, a2, a3, a4);
        return 0;
    }

    // Five arguments and more: every one registered in CD2 returns nothing.
    template <class C, class R, class A1, class A2, class A3, class A4, class A5>
    class cMemberScriptMethod5;

    template <class C, class A1, class A2, class A3, class A4, class A5>
    class cMemberScriptMethod5<C, void, A1, A2, A3, A4, A5> : public cScriptMethod
    {
    public:
        cMemberScriptMethod5(const char *name, void (C::*method)(A1, A2, A3, A4, A5))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
    private:
        void (C::*m_pMethod)(A1, A2, A3, A4, A5);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod5,
            CD2_SIZE(cMemberScriptMethod5, 0x10)
            CD2_OFFSET(cMemberScriptMethod5, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3, class A4, class A5>
    int cMemberScriptMethod5<C, void, A1, A2, A3, A4, A5>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        C *pObject = static_cast<C *>(pHost);
        void (C::*pMethod)(A1, A2, A3, A4, A5) = m_pMethod;
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        typename tScriptValue<A4>::Type a4;
        typename tScriptValue<A5>::Type a5;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        tScriptArg<A4>::GetValue(L, 5, a4);
        tScriptArg<A5>::GetValue(L, 6, a5);
        (pObject->*pMethod)(a1, a2, a3, a4, a5);
        return 0;
    }

    // From six arguments on, CD2 reads them in a function of its own, which takes the object, the member pointer and the
    // Lua state (cCharacterEntityIF's MoveAndPrimaryFire: invoke 0x823FAAD0, call 0x823FC5A8; the name is ours).
    template <class C, class R, class A1, class A2, class A3, class A4, class A5, class A6>
    class cMemberScriptMethod6;

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6>
    class cMemberScriptMethod6<C, void, A1, A2, A3, A4, A5, A6> : public cScriptMethod
    {
    public:
        cMemberScriptMethod6(const char *name, void (C::*method)(A1, A2, A3, A4, A5, A6))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
        static int Call(C *pObject, void (C::*pMethod)(A1, A2, A3, A4, A5, A6), lua_State *L);
    private:
        void (C::*m_pMethod)(A1, A2, A3, A4, A5, A6);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod6,
            CD2_SIZE(cMemberScriptMethod6, 0x10)
            CD2_OFFSET(cMemberScriptMethod6, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6>
    int cMemberScriptMethod6<C, void, A1, A2, A3, A4, A5, A6>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        return Call(static_cast<C *>(pHost), m_pMethod, L);
    }

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6>
    int cMemberScriptMethod6<C, void, A1, A2, A3, A4, A5, A6>::Call(C *pObject, void (C::*pMethod)(A1, A2, A3, A4, A5, A6), lua_State *L)
    {
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        typename tScriptValue<A4>::Type a4;
        typename tScriptValue<A5>::Type a5;
        typename tScriptValue<A6>::Type a6;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        tScriptArg<A4>::GetValue(L, 5, a4);
        tScriptArg<A5>::GetValue(L, 6, a5);
        tScriptArg<A6>::GetValue(L, 7, a6);
        (pObject->*pMethod)(a1, a2, a3, a4, a5, a6);
        return 0;
    }

    template <class C, class R, class A1, class A2, class A3, class A4, class A5, class A6, class A7>
    class cMemberScriptMethod7;

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6, class A7>
    class cMemberScriptMethod7<C, void, A1, A2, A3, A4, A5, A6, A7> : public cScriptMethod
    {
    public:
        cMemberScriptMethod7(const char *name, void (C::*method)(A1, A2, A3, A4, A5, A6, A7))
            : cScriptMethod(name), m_pMethod(method) {}
        virtual int Invoke(lua_State *);
        static int Call(C *pObject, void (C::*pMethod)(A1, A2, A3, A4, A5, A6, A7), lua_State *L);
    private:
        void (C::*m_pMethod)(A1, A2, A3, A4, A5, A6, A7);
        CD2_LAYOUT_CHECKS(cMemberScriptMethod7,
            CD2_SIZE(cMemberScriptMethod7, 0x10)
            CD2_OFFSET(cMemberScriptMethod7, m_pMethod, 8))
    };

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6, class A7>
    int cMemberScriptMethod7<C, void, A1, A2, A3, A4, A5, A6, A7>::Invoke(lua_State *L)
    {
        cScriptHost *pHost = *static_cast<cScriptHost **>(lua_touserdata(L, 1));
        return Call(static_cast<C *>(pHost), m_pMethod, L);
    }

    template <class C, class A1, class A2, class A3, class A4, class A5, class A6, class A7>
    int cMemberScriptMethod7<C, void, A1, A2, A3, A4, A5, A6, A7>::Call(C *pObject, void (C::*pMethod)(A1, A2, A3, A4, A5, A6, A7), lua_State *L)
    {
        typename tScriptValue<A1>::Type a1;
        typename tScriptValue<A2>::Type a2;
        typename tScriptValue<A3>::Type a3;
        typename tScriptValue<A4>::Type a4;
        typename tScriptValue<A5>::Type a5;
        typename tScriptValue<A6>::Type a6;
        typename tScriptValue<A7>::Type a7;
        tScriptArg<A1>::GetValue(L, 2, a1);
        tScriptArg<A2>::GetValue(L, 3, a2);
        tScriptArg<A3>::GetValue(L, 4, a3);
        tScriptArg<A4>::GetValue(L, 5, a4);
        tScriptArg<A5>::GetValue(L, 6, a5);
        tScriptArg<A6>::GetValue(L, 7, a6);
        tScriptArg<A7>::GetValue(L, 8, a7);
        (pObject->*pMethod)(a1, a2, a3, a4, a5, a6, a7);
        return 0;
    }

    // Inline: in every CD2 RegisterMethods a factory instance used once is expanded and one used more than once is called
    // (the LTCG once-referenced bonus), so the registrars call it once per method (cScriptTypeRegistration.h).
    template <class C, class R>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)())
    {
        return new cMemberScriptMethod<C, R>(name, method);
    }

    template <class C, class R, class A1>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1))
    {
        return new cMemberScriptMethod1<C, R, A1>(name, method);
    }

    template <class C, class R, class A1, class A2>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2))
    {
        return new cMemberScriptMethod2<C, R, A1, A2>(name, method);
    }

    template <class C, class R, class A1, class A2, class A3>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2, A3))
    {
        return new cMemberScriptMethod3<C, R, A1, A2, A3>(name, method);
    }

    template <class C, class R, class A1, class A2, class A3, class A4>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2, A3, A4))
    {
        return new cMemberScriptMethod4<C, R, A1, A2, A3, A4>(name, method);
    }

    template <class C, class R, class A1, class A2, class A3, class A4, class A5>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2, A3, A4, A5))
    {
        return new cMemberScriptMethod5<C, R, A1, A2, A3, A4, A5>(name, method);
    }

    template <class C, class R, class A1, class A2, class A3, class A4, class A5, class A6>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2, A3, A4, A5, A6))
    {
        return new cMemberScriptMethod6<C, R, A1, A2, A3, A4, A5, A6>(name, method);
    }

    template <class C, class R, class A1, class A2, class A3, class A4, class A5, class A6, class A7>
    inline cScriptMethod *CreateScriptMethod(const char *name, R (C::*method)(A1, A2, A3, A4, A5, A6, A7))
    {
        return new cMemberScriptMethod7<C, R, A1, A2, A3, A4, A5, A6, A7>(name, method);
    }
}
#endif
