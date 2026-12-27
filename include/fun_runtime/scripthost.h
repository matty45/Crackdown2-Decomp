// Fun_Runtime::cScriptHost: CD2's 0x1C-byte script interface, identified by its class
// descriptor at 0x8276ED30 (class ID 1009, name cScriptHost, size 0x1C).
// The destructor at 0x8276F0C0 restores the primary vtable at +0 and the registered
// interface vtable at +0x14, then calls cSafeDeletable's destructor (0x8264B398).
// cNonGameBase embeds this base at +0x1C. The byte flag at +0x18 is set while the
// host has a Lua instance in the global "InstanceTable" (0x8276F4B0 sets it,
// 0x8276F6C8 clears it); its name is ours. Slot 2 is RuffKing's cAIEventHandler::Notify
// (cAiPlayer's override 0x823E9FD0 reads its event's subscription), and slot 5 is its
// RetDebugString: the default (0x8276F340) asks the Lua instance for "RetDebugString".
// Slot 3 is now called RetScriptPosition (our descriptive name). It is distinct
// from cNonGameBase's primary RetPosition: the latter forwards to this script
// interface by default, while physics classes override the primary slot.
#ifndef FUN_RUNTIME_SCRIPTHOST_H
#define FUN_RUNTIME_SCRIPTHOST_H
#include "fun_runtime/safedeletable.h"
#include "fun_runtime/class.h"
#include "fun_runtime/script_id.h"
#include <stdarg.h>
struct lua_State;
namespace AI { class cAIEvent; class cAIEventSubscription; }
namespace Fun_Runtime {
class cString;
class cScriptTypeRegistration;
class cScriptHost : public cSafeDeletable, public cRegisteredClass {
    public:
        // CD2 0x8276ED30 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcScriptHostClass;

public:
    cScriptHost() : m_bHasInstance(false) {}
    virtual ~cScriptHost();
    // Descriptive name is ours: CD2 slot 1 returns the 0x24-byte script registrar
    // constructed by 0x82772828. Concrete overrides return their own registrar.
    virtual const cScriptTypeRegistration *RetScriptTypeRegistration() const;
    virtual void Notify(AI::cAIEvent *pEvent);
    virtual Vec3 RetScriptPosition() const;
    virtual const char *RetName() const;
    virtual cString RetDebugString();
    // Inline: CD2's one copy (0x823E5800) lies among the AI event objects, not in cScriptHost's own code.
    virtual const cClass &RetClass() const { return *ms_pcScriptHostClass; }
    virtual bool IsA(const cClass &) const;
    // CD2's script method "RetPosition" (0x8276ECE0) calls the virtual.
    Vec3 RetPosition() const;
    // CD2's script methods (their registrar is 0x8276EDC8). Both subscribe functions end at 0x8276F198: the linker folds
    // SubscribeWithID, whose user data is an ID that Lua holds as a light userdata (invoke 0x8276FEA0).
    AI::cAIEventSubscription *Subscribe(int nEventId, cScriptHost *pSourceFilter, unsigned int nUserData);
    AI::cAIEventSubscription *SubscribeWithID(int nEventId, cScriptHost *pSourceFilter, cScriptID ID);
    // CD2 script method "SubscribeImmediate" (0x8276F1B8, 51 callers): the behaviours pass their script host, the
    // event ID, the source's script host and a user word, and keep the subscription it returns, as RuffKing's
    // cAIEventHandler::SubscribeImmediate(nEventId, pSourceFilter, nUserData) does.
    AI::cAIEventSubscription *SubscribeImmediate(int nEventId, cScriptHost *pSourceFilter, unsigned int nUserData);
    AI::cAIEventSubscription *Unsubscribe(AI::cAIEventSubscription *pSubscription);
    // CD2 0x8276F278: posts a cCustomEvent with this host as its source, and returns the event.
    cScriptHost *NotifyCustomEvent(unsigned int nCustomEvent);
    void TerminateScript();
    // CD2 0x8276F7D8 (name ours): runs a non-empty Lua file through cScriptManager::RunLuaFile, then calls what it left
    // on the stack with this host's instance and the variable arguments, as the format string describes them.
    // cStaticInterestingObject::HandleEvents (0x82455E78) passes its script file and "".
    bool RunScriptFile(const char *pFileName, const char *pFormat, ...);
    // CD2 0x8276F8C0 (name ours): calls the method pMethodName of this host's Lua instance the same way.
    bool CallScriptMethod(const char *pMethodName, const char *pFormat, ...);
    // CD2 0x8276F970 (name ours): pushes the arguments the format string lists, calls the function below them and,
    // after a ':', reads the results back. Static: it takes the format string first and no host.
    static bool CallPushedFunction(const char *pFormat, va_list args);
    // CD2 0x8276F400 (name ours): pushes this host's Lua instance, creating it on first use.
    bool PushInstance(lua_State *L);
    // CD2 0x8276F4B0 (name ours): builds the instance with the type's "Create" function and stores it in the global
    // Lua table "InstanceTable" under this host's address.
    bool CreateInstance(lua_State *L);
    // CD2 0x8276F6C8 (name ours): calls the instance's "Terminate" and clears its entry in "InstanceTable".
    void RemoveFromInstanceTable(lua_State *L);
private:
    bool m_bHasInstance;
public:
    CD2_LAYOUT_CHECKS(cScriptHost,
        CD2_SIZE(cScriptHost, 0x1C)
        CD2_OFFSET(cScriptHost, m_bHasInstance, 0x18))
};
}
#endif
