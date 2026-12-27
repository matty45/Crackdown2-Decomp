// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "Anim/cEquipmentDetonatorAnimationProfile.h"
#include "rws/classfactory.h"

namespace Anim
{
    RWS::CAttributeHandler *cEquipmentDetonatorAnimationProfile::MakeNew(const RWS::CAttributePacket &attr, bool)
    {
        return new cEquipmentDetonatorAnimationProfile(attr);
    }

    const char *cEquipmentDetonatorAnimationProfile::RetClassName() const
    {
        return "cEquipmentDetonatorAnimationProfile";
    }

    void cEquipmentDetonatorAnimationProfile::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        cSpecificAnimationProfile::HandleAttributes(attr);
        cProfileDataEquipmentDetonator::HandleAttributeData(*this, attr);
    }

    static RWS::CClassFactory::CRegistrar cEquipmentDetonatorAnimationProfileRegistrar(
        "cEquipmentDetonatorAnimationProfile", cEquipmentDetonatorAnimationProfile::MakeNew, 0x40, false);
}
