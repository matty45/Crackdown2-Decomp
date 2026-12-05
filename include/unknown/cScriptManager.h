#include "rws/attributes.h"
// unknown::cScriptManager (Crackdown 2): interface stand-in. CD2 constructor 0x82770388
// calls cNonGameBase and installs cDebugPageHandler at +0x7C (base table 0x8212DC9C).
// String storage is recovered from its constructor/destructor; other fields remain opaque.
// StaticCreateClass (0x82770218) builds cClass(0x60B, "cScriptManager", 0x430); 0x430 is the size its registrar gives.
#ifndef UNKNOWN_CSCRIPTMANAGER_H
#define UNKNOWN_CSCRIPTMANAGER_H

#include "fun_runtime/class.h"
#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/stringc.h"
#include "fun_runtime/vector.h"
#include "rws/eventid.h"

struct lua_State;
struct lua_Debug;

namespace unknown
{
    // Names from CD2's constructor registrations; declaration scope is ours.
    extern RWS::CEventId iMsgScriptManagerBeginPlay;
    extern RWS::CEventId iMsgScriptManagerEndPlay;
    // CD2 0x8309789D: initialized true in .data, cleared by the script binding 0x825D70D8.
    // Read by the script method RetMissionsEnabled; the name is ours.
    // The setter lies outside the scaffolded sources; LTCG otherwise folds this load.
    extern volatile bool g_bMissionsEnabled; // volatile: CD2 keeps the byte load; setter 0x825D70D8 is unscaffolded
    class cScriptManager : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        // CD2 0x82770388: the allocation factory calls this constructor out of line.
        cScriptManager();
        virtual ~cScriptManager(); // CD2 0x827705D8
        // CD2 0x82771360: script method "RetMissionsEnabled"; a file-wide state query.
        bool RetMissionsEnabled() const;
        // CD2 0x82771608: lua_sethook callback; counts instructions in ms_pInstance.
        static void InstructionHook(lua_State *, lua_Debug *);
        // CD2 0x82770AD0: pushes "require", selects it and runs a script chunk. Name ours.
        bool RunLuaFile(const char *name, int length, int nresults);
        // CD2's installed tables identify these overrides, but their bodies at
        // 0x82770140/0x82770150 lie outside the scaffolded source range.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x82770208: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x827701F8: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x82770E18: slot 5 of this class's event-handler table (0x821472A0).
        virtual void HandleEvents(RWS::CMsg &);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcScriptManagerClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        // Descriptive member names are ours. Constructor/destructor strides prove
        // the 32 0x1C-byte strings and the string-vector layout at +0x418.
        Fun_Runtime::cStringc m_ScriptNames[32];
        unsigned char m_unmodelled400[0x40C - 0x400];
        // CD2 0x82771608 increments this dword by 100 from the Lua hook; name is ours.
        int m_nLuaInstructionCount;
        unsigned char m_unmodelled410[0x418 - 0x410];
        std::vector<Fun_Runtime::cStringc> m_SearchPaths;
        lua_State *m_pLuaState;                 // 0x428: created by the play handler
        unsigned char m_unmodelled42C[4];
        static cScriptManager *ms_pInstance;
        // CD2: cScriptManager's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x827FBD60
    private:
        CD2_LAYOUT_CHECKS(cScriptManager,
            CD2_SIZE(cScriptManager, 0x430)
            CD2_OFFSET(cScriptManager, m_ScriptNames, 0x80)
            CD2_OFFSET(cScriptManager, m_nLuaInstructionCount, 0x40C)
            CD2_OFFSET(cScriptManager, m_SearchPaths, 0x418)
            CD2_OFFSET(cScriptManager, m_pLuaState, 0x428))
    };
}

#endif // UNKNOWN_CSCRIPTMANAGER_H
