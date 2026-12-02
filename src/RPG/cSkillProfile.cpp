// src/RPG/cSkillProfile.cpp
//
// Class: cSkillProfile (namespace: RPG). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cSkillProfile.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/RPG/cSkillProfile.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/RPG/cSkillProfile.cpp

#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "RPG/cSkillProfile.h"
#include "cd2/memory.h"

namespace RPG
{
    const char *cSkillProfile::RetClassName() const
    {
        return "cSkillProfile";
    }

    Fun_Runtime::cClass &cSkillProfile::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cSkillProfileClass = new Fun_Runtime::cClass(0x609, "cSkillProfile", 0x5A8);
        return *cSkillProfileClass;
    }

    const Fun_Runtime::cClass *cSkillProfile::ms_pcSkillProfileClass = &cSkillProfile::StaticCreateClass();

    const Fun_Runtime::cClass &cSkillProfile::RetClass() const
    {
        return *ms_pcSkillProfileClass;
    }

    bool cSkillProfile::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcSkillProfileClass->IsA(c);
    }

    static RWS::CClassFactory::CRegistrar cSkillProfileRegistrar(
        "cSkillProfile", cSkillProfile::MakeNew, 0x5A8, false);

    // CD2 0x82FFD480: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cSkillProfilecNonGameBaseInheritRegistrar(
        RPG::cSkillProfile::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x827534A0: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cSkillProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cSkillProfile(packet);
    }

    cSkillProfile::~cSkillProfile()
    {
        if (G_pDLCSkillProfile == this)
        {
            G_pDLCSkillProfile = NULL;
            if (G_pSkillProfile == this)
                G_pSkillProfile = G_pFullGameSkillProfile;
        }
        else if (G_pFullGameSkillProfile == this)
        {
            G_pFullGameSkillProfile = NULL;
            if (G_pSkillProfile == this)
                G_pSkillProfile = NULL;
        }
        else if (G_pDemoSkillProfile == this)
        {
            G_pDemoSkillProfile = NULL;
            if (G_pSkillProfile == this)
                G_pSkillProfile = NULL;
        }
    }
}
