#ifndef Anim_cGenericUpperBodyAnimationProfile_H
#define Anim_cGenericUpperBodyAnimationProfile_H

#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cProfileDataGenericUpperBody.h"

namespace Anim
{
    // RuffKing's bases (cAnimHandlerGenericUpperBody.h); size 0x40 from the registrar. CD2's MakeNew (0x824EF518) stores the
    // shared profile-data table 0x8211018C at +0x3C before and after installing this class's tables (primary 0x821101C4).
    // HandleAttributes (slot 1) is the 4-byte tail call 0x824EF4B8 that both generic profiles share.
    class cGenericUpperBodyAnimationProfile : public cSpecificAnimationProfile, public cProfileDataGenericUpperBody
    {
    public:
        // __forceinline: CD2 inlines this constructor into MakeNew over cSpecificAnimationProfile's out-of-line
        // constructor (0x824E00A8).
        __forceinline cGenericUpperBodyAnimationProfile(const RWS::CAttributePacket &)
            : cProfileDataGenericUpperBody(static_cast<cSpecificAnimationProfile &>(*this)) {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void HandleAttributes(const RWS::CAttributePacket &);

        CD2_LAYOUT_CHECKS(cGenericUpperBodyAnimationProfile, CD2_SIZE(cGenericUpperBodyAnimationProfile, 0x40))
    };
}

#endif
