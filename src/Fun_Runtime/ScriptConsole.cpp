// src/Fun_Runtime/ScriptConsole.cpp
//
// The script system's console functions. The file and its functions' C++ names are ours; the script names are CD2's.
// CD2 links this object between cScriptManager's and cScriptTypeRegistration.cpp's: its initializer run
// (0x83000F48..0x830013A8) reads its own copy of the global constants (0x83206310) and registers four free script
// functions, "ConsoleCommand" (0x82771EB0, the first function after cScriptManager's code), "WarnMsg", "Emit" and
// "ConsoleOutput" (0x82771F40).

// Header constants: CD2's initializer run for this object shows these headers' constants in this order
// (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/cScriptTypeRegistry.h"
#include "fun_runtime/static_script_method.h"
#include "GDb/console.h"
#include "cd2/memory.h"

namespace Fun_Runtime
{
    // Script output that the release build drops: CD2 registers one empty function for both.
    void WarnMsg(const char *)
    {
    }

    void Emit(const char *)
    {
    }

    void ConsoleOutput(const char *szText)
    {
        GDb::ConsoleOutput(L"%S", szText);
    }

    // Built in place, not through CreateStaticScriptMethod: CD2 expands the descriptor in all four initializers, where it
    // calls a factory that several registrations share.
    static cScriptFunctionRegistration WarnMsgRegistration(new cStaticScriptMethod1<void, const char *>("WarnMsg", 0, WarnMsg));
    static cScriptFunctionRegistration EmitRegistration(new cStaticScriptMethod1<void, const char *>("Emit", 0, Emit));
    static cScriptFunctionRegistration ConsoleOutputRegistration(
        new cStaticScriptMethod1<void, const char *>("ConsoleOutput", 0, ConsoleOutput));
}
