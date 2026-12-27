#include "Vehicle/cCarDamageProfile.h"
#include "Anim/cAnimationProfile.h"
#include "rws/msg.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"

namespace Anim
{
    // CD2 0x826A6528 (folded with cSpecificAnimationProfile's slot 5).
    void cAnimationProfile::HandleEvents(RWS::CMsg &msg)
    {
        if (msg.Id == m_Msg_Return_Self)
            msg.pData = this;
    }
}

namespace Vehicle
{
    const char *cCarDamageProfile::RetClassName() const
    {
        return "cCarDamageProfile";
    }

    static RWS::CClassFactory::CRegistrar cCarDamageProfileRegistrar(
        "cCarDamageProfile", cCarDamageProfile::MakeNew, 0x230, false);

    // CD2 0x826A55F0: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cCarDamageProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cCarDamageProfile;
    }
}
