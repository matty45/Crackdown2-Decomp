// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "Anim/cCrouchAnimationProfile.h"
#include "rws/classfactory.h"

namespace Anim
{
    RWS::CAttributeHandler *cCrouchAnimationProfile::MakeNew(const RWS::CAttributePacket &attr, bool)
    {
        return new cCrouchAnimationProfile(attr);
    }

    void cCrouchAnimationProfile::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cSpecificAnimationProfile::HandleAttributes(packet);
        cProfileDataCrouch::HandleAttributeData(*this, packet);
    }

    const char *cCrouchAnimationProfile::RetClassName() const
    {
        return "cCrouchAnimationProfile";
    }

    static RWS::CClassFactory::CRegistrar cCrouchAnimationProfileRegistrar(
        "cCrouchAnimationProfile", cCrouchAnimationProfile::MakeNew, 0x5C, false);
}
