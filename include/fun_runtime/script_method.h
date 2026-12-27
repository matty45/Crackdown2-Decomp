// STAND-IN: descriptive method-descriptor name is ours. CD2 factories allocate
// 16 bytes: a one-slot invocation vptr, borrowed name at +4, and an eight-byte
// member-function pointer at +8. The common factory ABI passes that pointer in r4.
#ifndef FUN_RUNTIME_SCRIPT_METHOD_H
#define FUN_RUNTIME_SCRIPT_METHOD_H
#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/scripthost.h"
#include "fun_runtime/script_id.h"
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/mtx.h"
struct lua_State;
namespace AI
{
    class cAIEventSubscription;
}
// The Lua calls the Invoke bodies make, declared as the middleware's Lua 5.0.2 (float numbers) has them: this
// header cannot include it, because the benchmark sandboxes copy include/ without src/middleware.
extern "C"
{
    void *lua_touserdata(lua_State *L, int idx);
    void lua_pushboolean(lua_State *L, int b);
    void lua_pushnumber(lua_State *L, float n);
    void lua_pushnil(lua_State *L);
    void lua_pushlightuserdata(lua_State *L, void *p);
    void lua_pushstring(lua_State *L, const char *s);
    float lua_tonumber(lua_State *L, int idx);
    int lua_toboolean(lua_State *L, int idx);
    const char *lua_tostring(lua_State *L, int idx);
}

namespace Fun_Runtime
{
    class cScriptMethod
    {
    public:
        virtual int Invoke(lua_State *) = 0;
    protected:
        explicit cScriptMethod(const char *name) : m_pName(name) {}
        const char *m_pName;
        CD2_LAYOUT_CHECKS(cScriptMethod,
            CD2_SIZE(cScriptMethod, 8)
            CD2_OFFSET(cScriptMethod, m_pName, 4))
    };

    // CD2 0x8276F3A0 (outside the scaffolded files; the name is ours) pushes an object result as its script host:
    // the invokes pass the object's cScriptHost base, null for a null object (0x8252C960, 0x823FC120).
    void PushScriptHost(lua_State *L, cScriptHost *pHost);
    // CD2 0x82772070 (the name is ours): pushes a table with the fields "x", "y" and "z"
    // and returns the number of values pushed.
    int PushVec3(lua_State *L, const Vec3 &vec);
    // CD2 0x82772138 (the name is ours): pushes a table of the four rows, "vRight", "vUp", "vAt" and "vPos".
    int PushMtx(lua_State *L, const Mtx &mtx);

    // Pushes a script method's result and returns the number of Lua values pushed: booleans as Lua booleans, numbers (a
    // byte too: cCharacterEntityIF's RetMovementType, 0x823EB828) as Lua numbers. Burn's IScriptContext::PushValue, a
    // later form of this code, returns the count too; here the vector invokes return PushVec3's result (0x823FBB30), and
    // each other kind of result reads its own object's copy of CONST_INT_1. Class templates rather than overloaded
    // functions: the LTCG model takes the address of every free function a file defines.
    template <class T> struct tScriptResult;
    template <> struct tScriptResult<bool>
    {
        static int PushValue(lua_State *L, bool b) { lua_pushboolean(L, b); return g_GlobalConstants.CONST_INT_1; }
    };
    template <> struct tScriptResult<float>
    {
        static int PushValue(lua_State *L, float f) { lua_pushnumber(L, f); return g_GlobalConstants.CONST_INT_1; }
    };
    template <> struct tScriptResult<int>
    {
        static int PushValue(lua_State *L, int n)
        {
            lua_pushnumber(L, static_cast<float>(n));
            return g_GlobalConstants.CONST_INT_1;
        }
    };
    template <> struct tScriptResult<unsigned int>
    {
        static int PushValue(lua_State *L, unsigned int n)
        {
            lua_pushnumber(L, static_cast<float>(n));
            return g_GlobalConstants.CONST_INT_1;
        }
    };
    template <> struct tScriptResult<unsigned char>
    {
        static int PushValue(lua_State *L, unsigned char n)
        {
            lua_pushnumber(L, static_cast<float>(n));
            return g_GlobalConstants.CONST_INT_1;
        }
    };
    // A string is pushed as one (cNonGameBase's RetProtoTypeName, 0x82654278).
    template <> struct tScriptResult<const char *>
    {
        static int PushValue(lua_State *L, const char *s) { lua_pushstring(L, s); return g_GlobalConstants.CONST_INT_1; }
    };
    template <class T> struct tScriptResult<T *>
    {
        static int PushValue(lua_State *L, T *p) { PushScriptHost(L, p); return g_GlobalConstants.CONST_INT_1; }
    };
    // An untyped pointer is a light userdata, nil when null (cCharacterEntityIF's RetRooftopPoint, 0x8226E980).
    template <> struct tScriptResult<void *>
    {
        static int PushValue(lua_State *L, void *p)
        {
            if (p)
                lua_pushlightuserdata(L, p);
            else
                lua_pushnil(L);
            return g_GlobalConstants.CONST_INT_1;
        }
    };
    // So is an event subscription (cScriptHost's Subscribe, 0x8276FDC0).
    template <> struct tScriptResult<AI::cAIEventSubscription *> : tScriptResult<void *> {};
    // A vector returned by reference is pushed as it is; one returned by value is rebuilt from its three components,
    // w = 1, and passed on by value (0x823FBBB0 for a Vec3, 0x823FBE50 for an OldVec3), as Burn's PushValue(Vec3) takes
    // it. The by-value parameter shows in the stack frame: it shares the member pointer's slot.
    template <> struct tScriptResult<const Vec3 &>
    {
        static int PushValue(lua_State *L, const Vec3 &vec) { return PushVec3(L, vec); }
    };
    template <> struct tScriptResult<Vec3>
    {
        static int PushVector(lua_State *L, Vec3 vec) { return PushVec3(L, vec); }
        static int PushValue(lua_State *L, const Vec3 &vec) { return PushVector(L, Vec3(vec.x, vec.y, vec.z)); }
    };
    template <> struct tScriptResult<OldVec3>
    {
        static int PushValue(lua_State *L, const OldVec3 &vec)
        {
            return tScriptResult<Vec3>::PushVector(L, Vec3(vec.x, vec.y, vec.z));
        }
    };

    // CD2 0x827723E0 (the name is ours): reads the table at stack index n as fields "x",
    // "y" and "z" into a three-float vector.
    OldVec3 ScriptToOldVec3(lua_State *L, int n);
    // CD2 0x82772460 (the name is ours): reads the matrix table at stack index n.
    Mtx ScriptToMtx(lua_State *L, int n);
    // CD2 0x82772280 (the name is ours): the light userdata at stack index n, null for
    // nil, a Lua argument error for anything else.
    void *ScriptToPointer(lua_State *L, int n);
    // CD2 0x827722E8 (the name is ours): the same for an event subscription.
    AI::cAIEventSubscription *ScriptToSubscription(lua_State *L, int n);
    // CD2 0x82772350 (the name is ours): the ID held as a light userdata at stack index n, 0 for nil.
    cScriptID ScriptToID(lua_State *L, int n);

    // The type an invoke keeps an argument in until the call: a Vec3 parameter is held as three floats and converted for
    // the call (0x823FC980 keeps them in registers and builds the Vec3, w = 1, last).
    template <class T> struct tScriptValue { typedef T Type; };
    template <> struct tScriptValue<Vec3> { typedef OldVec3 Type; };
    template <> struct tScriptValue<const Vec3 &> { typedef OldVec3 Type; };

    // Reads a script method's argument at Lua stack index n into the caller's variable, as Burn's
    // IScriptContext::GetValue(int, T &) does: numbers through lua_tonumber (CD2's void(float) invoke 0x82609358),
    // converted for integer parameters (fctiwz for int, fctidz for unsigned int: 0x823EB738), and flags through
    // lua_toboolean tested against zero (0x827260E0). Class templates, as tScriptResult.
    template <class T> struct tScriptArg;
    template <> struct tScriptArg<float>
    {
        static void GetValue(lua_State *L, int n, float &value) { value = lua_tonumber(L, n); }
    };
    template <> struct tScriptArg<int>
    {
        static void GetValue(lua_State *L, int n, int &value) { value = static_cast<int>(lua_tonumber(L, n)); }
    };
    template <> struct tScriptArg<unsigned int>
    {
        static void GetValue(lua_State *L, int n, unsigned int &value)
        {
            value = static_cast<unsigned int>(lua_tonumber(L, n));
        }
    };
    template <> struct tScriptArg<bool>
    {
        static void GetValue(lua_State *L, int n, bool &value) { value = lua_toboolean(L, n) != 0; }
    };
    // A byte goes through the unsigned conversion and keeps the low byte (cPopulationZone's 0x8280CCD8); a string is
    // the Lua string itself.
    template <> struct tScriptArg<unsigned char>
    {
        static void GetValue(lua_State *L, int n, unsigned char &value)
        {
            value = static_cast<unsigned char>(lua_tonumber(L, n));
        }
    };
    // A half-word likewise keeps the low half (cAIPlayer's SetShotsRemaining, 0x823EB7B0).
    template <> struct tScriptArg<unsigned short>
    {
        static void GetValue(lua_State *L, int n, unsigned short &value)
        {
            value = static_cast<unsigned short>(lua_tonumber(L, n));
        }
    };
    template <> struct tScriptArg<const char *>
    {
        static void GetValue(lua_State *L, int n, const char *&value) { value = lua_tostring(L, n); }
    };
    // An object argument: the userdata holds the object's script host, converted to the parameter type; no userdata, or
    // no host, gives null (0x8280CC58).
    template <class T> struct tScriptArg<T *>
    {
        static void GetValue(lua_State *L, int n, T *&value)
        {
            cScriptHost **ppHost = static_cast<cScriptHost **>(lua_touserdata(L, n));
            value = ppHost && *ppHost ? static_cast<T *>(*ppHost) : 0;
        }
    };
    template <> struct tScriptArg<void *>
    {
        static void GetValue(lua_State *L, int n, void *&value) { value = ScriptToPointer(L, n); }
    };
    template <> struct tScriptArg<AI::cAIEventSubscription *>
    {
        static void GetValue(lua_State *L, int n, AI::cAIEventSubscription *&value) { value = ScriptToSubscription(L, n); }
    };
    template <> struct tScriptArg<cScriptID>
    {
        static void GetValue(lua_State *L, int n, cScriptID &value) { value = ScriptToID(L, n); }
    };
    template <> struct tScriptArg<OldVec3>
    {
        static void GetValue(lua_State *L, int n, OldVec3 &value) { value = ScriptToOldVec3(L, n); }
    };
    // For a Vec3 parameter CD2 copies the three components only (as floats), where the copy above moves the whole object.
    template <> struct tScriptArg<Vec3>
    {
        static void CopyComponents(OldVec3 &value, const OldVec3 &vec)
        {
            value.x = vec.x;
            value.y = vec.y;
            value.z = vec.z;
        }
        static void GetValue(lua_State *L, int n, OldVec3 &value) { CopyComponents(value, ScriptToOldVec3(L, n)); }
    };
    template <> struct tScriptArg<const Vec3 &> : tScriptArg<Vec3> {};
    // CD2 copies the variable's old value into a by-value parameter that nothing reads, which selects the reader by its
    // type, then assigns the matrix ScriptToMtx returns (0x82654450).
    template <> struct tScriptArg<Mtx>
    {
        static void ReadValue(lua_State *L, int n, Mtx &value, Mtx) { value = ScriptToMtx(L, n); }
        static void GetValue(lua_State *L, int n, Mtx &value) { ReadValue(L, n, value, value); }
    };

    template <class C, class R>
    cScriptMethod *CreateConstScriptMethod(const char *, R (C::*)() const);
    template <class C, class R>
    cScriptMethod *CreateScriptMethod(const char *, R (C::*)());
}

#endif
