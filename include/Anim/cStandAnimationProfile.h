#ifndef Anim_cStandAnimationProfile_H
#define Anim_cStandAnimationProfile_H

#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cProfileDataStand.h"

namespace Anim
{
    // RuffKing's bases (cAnimHandlerStand.h); size 0x60 from the registrar. CD2's MakeNew (0x825149F0) stores the
    // profile-data table 0x82110E80 at +0x3C before and after installing this class's tables (primary 0x82110E84).
    class cStandAnimationProfile : public cSpecificAnimationProfile, public cProfileDataStand
    {
    public:
        // __forceinline: CD2 inlines this constructor into MakeNew over cSpecificAnimationProfile's out-of-line
        // constructor (0x824E00A8).
        __forceinline cStandAnimationProfile(const RWS::CAttributePacket &)
            : cProfileDataStand(static_cast<cSpecificAnimationProfile &>(*this)) {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // Inline in RuffKing; CD2's copy (0x823B2B18, slot 1) was kept from another object.
        virtual void HandleAttributes(const RWS::CAttributePacket &attr)
        {
            cSpecificAnimationProfile::HandleAttributes(attr);
            cProfileDataStand::HandleAttributeData(*this, attr);
        }

        CD2_LAYOUT_CHECKS(cStandAnimationProfile, CD2_SIZE(cStandAnimationProfile, 0x60))
    };
}

#endif
