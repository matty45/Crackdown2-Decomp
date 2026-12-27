// src/cExplosivesSkillProfile.cpp
//
// Class: cExplosivesSkillProfile (namespace: RPG). Set up automatically: no function is matched yet. The address
// range and the evidence for it are in config/splits.txt; RuffKing's object for it is cExplosivesSkillProfile.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/RPG/cExplosivesSkillProfile.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cExplosivesSkillProfile.cpp


// CD2 0x82753190.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "rws/classfactory.h"
#include "RPG/cExplosivesSkillProfile.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "rw/rwmem.h"
#include "rws/msg.h"

// CD2 calls external assign at 0x82438418 with offset/count arguments;
// suppress local LTCG specialization of this shared string instantiation.
extern template std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> > &
    std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> >::assign(
        const std::basic_string<wchar_t, std::char_traits<wchar_t>, Fun_Runtime::cAllocator<wchar_t> > &, size_t, size_t);

namespace RPG
{
    const Fun_Runtime::cClass &cExplosivesSkillProfile::RetClass() const
    {
        return *ms_pcExplosivesSkillProfileClass;
    }

    bool cExplosivesSkillProfile::IsA(const Fun_Runtime::cClass &testClass) const
    {
        return ms_pcExplosivesSkillProfileClass->IsA(testClass);
    }

    const char *cExplosivesSkillProfile::RetClassName() const
    {
        return "cExplosivesSkillProfile";
    }

    RWS::CAttributeHandler *cExplosivesSkillProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cExplosivesSkillProfile(packet);
    }

    Fun_Runtime::RetVal cExplosivesSkillProfile::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    Fun_Runtime::RetVal cExplosivesSkillProfile::Term()
    {
        return Ret_OK;
    }

    cExplosivesSkillProfile::~cExplosivesSkillProfile()
    {
        UnLinkMsg(m_Msg_Return_Self);
        UnRegisterMsg(m_Msg_Return_Self);
    }

    void cExplosivesSkillProfile::HandleEvents(RWS::CMsg &msg)
    {
        if (msg.Id == m_Msg_Return_Self)
            msg.pData = this;
    }

    void cExplosivesSkillProfile::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        for (RWS::CAttributeCommandIterator it(packet, "cExplosivesSkillProfile"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_AbsorbedExplosiveDamage:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_fAbsorbedExplosionPercent = value * 0.01f;
                }
                break;
            case CMD_Msg_Return_Self:
                {
                    Fun_Runtime::cString profileName(it->GetAs_char_ptr());
                    m_sProfileName = profileName;
                }
                ReplaceLinkedMsg(m_Msg_Return_Self, it->GetAs_char_ptr(), "return cExplosivesSkillProfile*");
                break;
            }
        }
    }

    // CD2 0x82FFD408 (initializer) and 0x83041D40 (at-exit destructor).
    Fun_Runtime::cClass &cExplosivesSkillProfile::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cExplosivesSkillProfileClass = new Fun_Runtime::cClass(0x607, "cExplosivesSkillProfile", 0xA4);
        return *cExplosivesSkillProfileClass;
    }

    const Fun_Runtime::cClass *cExplosivesSkillProfile::ms_pcExplosivesSkillProfileClass = &cExplosivesSkillProfile::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cExplosivesSkillProfilecNonGameBaseInheritRegistrar(
        cExplosivesSkillProfile::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cExplosivesSkillProfileRegistrar(
        "cExplosivesSkillProfile", cExplosivesSkillProfile::MakeNew, 0xA4, false);
}
