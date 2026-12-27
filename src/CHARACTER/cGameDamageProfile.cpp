#include "CHARACTER/cGameDamageProfile.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"

namespace CHARACTER
{
    const char pcGameDamageProfileClassID[] = "cGameDamageProfile";

    RWS::CAttributeHandler *cGameDamageProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cGameDamageProfile(packet);
    }

    const char *cGameDamageProfile::RetClassName() const
    {
        return "cGameDamageProfile";
    }

    void cGameDamageProfile::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        for (RWS::CAttributeCommandIterator it(attr, pcGameDamageProfileClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_PLAYER_TO_AI_DAMAGE_MODIFIER:
                m_fPlayerToAIDamageModifier = it->GetAs_Real();
                break;
            case CMD_AI_TO_PLAYER_DAMAGE_MODIFIER:
                m_fAIToPlayerDamageModifier = it->GetAs_Real();
                break;
            case CMD_AI_TO_AI_DAMAGE_MODIFIER:
                m_fAIToAIDamageModifier = it->GetAs_Real();
                break;
            case CMD_PLAYER_TO_PLAYER_DAMAGE_MODIFIER:
                m_fPlayerToPlayerDamageModifier = it->GetAs_Real();
                break;
            }
        }
        if (attr.IsInstanceCreationPacket())
            m_EventHandler.Register(this, attr.GetInstanceId());
    }

    static RWS::CClassFactory::CRegistrar cGameDamageProfileRegistrar(
        "cGameDamageProfile", cGameDamageProfile::MakeNew, 0x3C, false);
}
