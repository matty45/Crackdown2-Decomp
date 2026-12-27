// STAND-IN: Anim::cProfileDataGenericUpperBody, named by RuffKing's cAnimHandlerGenericUpperBody.h. CD2's profile-data table 0x8211018C, which
// cGenericUpperBodyAnimationProfile::MakeNew (0x824EF518) stores at +0x3C, holds only the shared empty body 0x82580578: the class reads no
// attributes of its own. cProfileDataGenericFullBody and cProfileDataGenericUpperBody share that folded table.
#ifndef ANIM_CPROFILEDATAGENERICUPPERBODY_H
#define ANIM_CPROFILEDATAGENERICUPPERBODY_H
#include "Anim/cAnimProfileData.h"
namespace Anim
{
    class cProfileDataGenericUpperBody : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory.
        __forceinline cProfileDataGenericUpperBody(cSpecificAnimationProfile &profile) : cAnimProfileData(profile) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &) {}
        CD2_LAYOUT_CHECKS(cProfileDataGenericUpperBody,
            CD2_SIZE(cProfileDataGenericUpperBody, 0x4))
    };
}
#endif
