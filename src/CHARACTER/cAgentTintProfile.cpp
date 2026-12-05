#include "CHARACTER/cAgentTintProfile.h"
#include "rws/classfactory.h"

namespace CHARACTER
{
    // CD2 0x830C15C8: the shared nine-entry tint palette; cTagParticipant::CalcTintColour reads entry 5.
    _XMCOLOR cAgentTintProfile::ms_anPalette[9];

    const char *cAgentTintProfile::RetClassName() const
    {
        return "cAgentTintProfile";
    }

    RWS::CAttributeHandler *cAgentTintProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        cAgentTintProfile *p = new cAgentTintProfile();
        return p;
    }

    static RWS::CClassFactory::CRegistrar cAgentTintProfileRegistrar(
        "cAgentTintProfile", cAgentTintProfile::MakeNew, 0x18, false);
}
