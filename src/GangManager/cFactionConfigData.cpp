// Matching update (2026-10-28): all seven mapped functions are strict EXACT,
// including MakeNew in plain and LTCG builds. The constructor notes below are historical.
// GangManager/cFactionConfigData.cpp: 6 of 7 functions byte-exact against Crackdown 2 (title update).
// Whole-file pilot 2 (2026-10-23, Sonnet 5.5; finished by Opus with the /Ob1 flag correction). Exact:
//   RetClassName 0x82676278, scalar deleting destructor 0x82676328, ~cFactionConfigData 0x82676378,
//   HandleAttributes 0x826763D8 (776 bytes), registrar initializer 0x82FDCB00 and at-exit destructor 0x83040248.
// Work in progress: MakeNew 0x826761B0. CD2 inlines the constructor into it; our code has the same stores, but its
// register allocation needs r31 where CD2 fits in r4-r11 (instruction-scheduling puzzle).
// Class names cConfigBase / cConfigB1 / cConfigB2 / cConfigList (see the header) are ours; the real names are unknown.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GangManager/cFactionConfigData.h"
#include "GangManager/cGangManager.h"
#include "GangManager/cFactionInfo.h"
#include "AI/cFactionTargetingProfile.h"
#include "editor/guid_event_handler.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "rw/rwmem.h"
#include "AI/cGangEnforcerLevelChangedEvent.h"

namespace GangManager
{
    const char *const cFactionConfigData::pcFactionConfigDataClassID = "cFactionConfigData";

    cFactionConfigData::~cFactionConfigData()
    {
    }

    const char *cFactionConfigData::RetClassName() const
    {
        return pcFactionConfigDataClassID;
    }

    // cFactionInfo's script-host virtuals, placed by the linker between cFactionConfigData's.
    const Fun_Runtime::cClass &cFactionInfo::RetClass() const
    {
        return *ms_pcFactionInfoClass;
    }

    bool cFactionInfo::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcFactionInfoClass->IsA(c);
    }

    const char *cFactionInfo::RetName() const
    {
        return m_sName.c_str();
    }

}

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cGangEnforcerLevelChangedEvent::RetScriptTypeRegistration() const
    {
        return &g_cGangEnforcerLevelChangedEvent;
    }
}

namespace GangManager
{
    void cFactionConfigData::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        for (RWS::CAttributeCommandIterator it(packet, pcFactionConfigDataClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 1:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_afLevelTriggers[0] = mem; }
                break;
            case 2:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_afLevelTriggers[1] = mem; }
                break;
            case 3:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_afLevelTriggers[2] = mem; }
                break;
            case 4:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_afLevelTriggers[3] = mem; }
                break;
            case 5:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_afLevelTriggers[4] = mem; }
                break;
            case 0:
                switch (rwSwap32(it->GetAs_UInt32()))
                {
                case 0: m_Faction = FACTION_CIVILIANS; break;
                case 1: m_Faction = FACTION_CELL; break;
                case 2: m_Faction = FACTION_AGENCY; break;
                case 3: m_Faction = FACTION_FREAKS; break;
                }
                break;
            case 6:
                m_pTargetingProfile = Editor::cGUIDLinker<AI::cFactionTargetingProfile>::LinkToObject(it->GetAs_RWSGUID());
                break;
            }
        }

        if (packet.IsInstanceCreationPacket())
        {
            cFactionInfo *pFaction = cGangManager::RetGangManager()->m_vFactionInfo[m_Faction];
            if (pFaction)
            {
                pFaction->m_nEnforcerRatingForLevel[0] = 0;
                for (unsigned char i = 1; i < 6; ++i)
                    pFaction->m_nEnforcerRatingForLevel[i] = (unsigned int)m_afLevelTriggers[i - 1];
                pFaction->m_nMaxEnforcerRating = pFaction->m_nEnforcerRatingForLevel[5];
                const AI::tAIFactionTargetData *pData = m_pTargetingProfile->RetFactionTargetData();
                if (pData)
                    pFaction->m_pTargetingData = pData;
            }
        }
    }

    RWS::CAttributeHandler *cFactionConfigData::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cFactionConfigData(packet);
    }

    static RWS::CClassFactory::CRegistrar cFactionConfigDataRegistrar(
        "cFactionConfigData", cFactionConfigData::MakeNew, 0x50, false);

    const Fun_Runtime::cClass *cFactionInfo::ms_pcFactionInfoClass = &cFactionInfo::StaticCreateClass();
}
