// STAND-IN: Anim::cLandVehicleProfileData, named by RuffKing's cLandVehicleHandler.h. CD2's profile-data table
// 0x821107B0, which cLandVehicleAnimationProfile::MakeNew (0x82506C48) stores at +0x3C, holds its HandleAttributeData
// (0x8235C7E8, in another object). The complete profile is 0x40 bytes, so this base is only its table pointer here.
#ifndef ANIM_CLANDVEHICLEPROFILEDATA_H
#define ANIM_CLANDVEHICLEPROFILEDATA_H
#include "Anim/cAnimProfileData.h"
namespace Anim
{
    class cLandVehicleProfileData : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory.
        __forceinline cLandVehicleProfileData(cSpecificAnimationProfile &profile) : cAnimProfileData(profile) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &);
        CD2_LAYOUT_CHECKS(cLandVehicleProfileData,
            CD2_SIZE(cLandVehicleProfileData, 0x4))
    };
}
#endif
