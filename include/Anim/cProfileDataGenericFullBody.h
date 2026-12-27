// STAND-IN: Anim::cProfileDataGenericFullBody, named by RuffKing's cAnimHandlerGenericFullBody.h. CD2's profile-data table 0x8211018C, which
// cGenericFullBodyAnimationProfile::MakeNew (0x824EF418) stores at +0x3C, holds only the shared empty body 0x82580578: the class reads no
// attributes of its own. cProfileDataGenericFullBody and cProfileDataGenericUpperBody share that folded table.
#ifndef ANIM_CPROFILEDATAGENERICFULLBODY_H
#define ANIM_CPROFILEDATAGENERICFULLBODY_H
#include "Anim/cAnimProfileData.h"
namespace Anim
{
    class cProfileDataGenericFullBody : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory.
        __forceinline cProfileDataGenericFullBody(cSpecificAnimationProfile &profile) : cAnimProfileData(profile) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &) {}
        CD2_LAYOUT_CHECKS(cProfileDataGenericFullBody,
            CD2_SIZE(cProfileDataGenericFullBody, 0x4))
    };
}
#endif
