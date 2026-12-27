// STAND-IN: Anim::cProfileDataEquipmentDetonator, named by RuffKing's cAnimHandlerEquipmentDetonator.h. Its table
// 0x82110C48 holds HandleAttributeData (0x82512DA0), which only opens an attribute iterator on the class's own
// commands: CD2's detonator profile reads none. The profile's HandleAttributes (0x82512D60) expands it.
#ifndef ANIM_CPROFILEDATAEQUIPMENTDETONATOR_H
#define ANIM_CPROFILEDATAEQUIPMENTDETONATOR_H
#include "Anim/cAnimProfileData.h"
namespace Anim
{
    class cProfileDataEquipmentDetonator : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory.
        __forceinline cProfileDataEquipmentDetonator(cSpecificAnimationProfile &profile) : cAnimProfileData(profile) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &attr)
        {
            RWS::CAttributeCommandIterator attrIt(attr, "cProfileDataEquipmentDetonator");
        }
        CD2_LAYOUT_CHECKS(cProfileDataEquipmentDetonator,
            CD2_SIZE(cProfileDataEquipmentDetonator, 0x4))
    };
}
#endif
