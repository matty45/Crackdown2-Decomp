// STAND-IN: descriptive registrar name is ours. CD2 constructor 0x82772828
// stores child/parent names at +4/+8, initializes two linked lists at +0xC/+0x18,
// and registers the 0x24-byte object with the script system. Its table at
// 0x82147460 contains a deleting destructor and a pure registration method.
#ifndef FUN_RUNTIME_CSCRIPTTYPEREGISTRATION_H
#define FUN_RUNTIME_CSCRIPTTYPEREGISTRATION_H
#include "cd2/layout.h"
#include "fun_runtime/pointer_list.h"
#include "fun_runtime/script_method.h"
namespace Fun_Runtime
{
    class cScriptTypeRegistration
    {
    public:
        cScriptTypeRegistration(const char *name, const char *parentName);
        virtual ~cScriptTypeRegistration(); // CD2 0x827728E0
        virtual void RegisterMethods() = 0;
        // Name ours: cScriptHost::CreateInstance (0x8276F4B0) passes the type's name to its Lua "Create" function.
        const char *RetName() const { return m_pName; }
    protected:
        const char *m_pName;
    private:
        const char *m_pParentName;
        // List storage is observed in the constructor; element types are unrecovered.
    protected:
        // First list receives the member-method descriptors in RegisterMethods, which pushes a factory's result for each
        // method. The factory is called there directly: through a helper every factory instance would have that one
        // caller, and CD2 expands an instance only where a registrar uses it once.
        cPointerList<cScriptMethod *> m_lMethods;
        // Second list (name ours): the static functions. cScriptManager's RegisterMethods (0x827702B0) pushes a 16-byte
        // descriptor for each (its own table, the name, this registration's type name and the function) into +0x18
        // through the same push_back (0x827FAF00).
        cPointerList<cScriptMethod *> m_lStaticMethods;
        CD2_LAYOUT_CHECKS(cScriptTypeRegistration,
            CD2_SIZE(cScriptTypeRegistration, 0x24)
            CD2_OFFSET(cScriptTypeRegistration, m_pName, 4)
            CD2_OFFSET(cScriptTypeRegistration, m_pParentName, 8)
            CD2_OFFSET(cScriptTypeRegistration, m_lMethods, 0xC)
            CD2_OFFSET(cScriptTypeRegistration, m_lStaticMethods, 0x18))
    };
}
#endif
