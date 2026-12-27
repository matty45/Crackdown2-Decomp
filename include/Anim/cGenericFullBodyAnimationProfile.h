#ifndef Anim_cGenericFullBodyAnimationProfile_H
#define Anim_cGenericFullBodyAnimationProfile_H

#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cProfileDataGenericFullBody.h"

namespace Anim
{
    // RuffKing's bases (cAnimHandlerGenericFullBody.h); size 0x40 from the registrar. CD2's MakeNew (0x824EF418) stores the
    // shared profile-data table 0x8211018C at +0x3C before and after installing this class's tables (primary 0x82110150).
    // HandleAttributes (slot 1) is the 4-byte tail call 0x824EF4B8 that both generic profiles share.
    class cGenericFullBodyAnimationProfile : public cSpecificAnimationProfile, public cProfileDataGenericFullBody
    {
    public:
        // __forceinline: CD2 inlines this constructor into MakeNew over cSpecificAnimationProfile's out-of-line
        // constructor (0x824E00A8).
        __forceinline cGenericFullBodyAnimationProfile(const RWS::CAttributePacket &)
            : cProfileDataGenericFullBody(static_cast<cSpecificAnimationProfile &>(*this)) {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void HandleAttributes(const RWS::CAttributePacket &);

        CD2_LAYOUT_CHECKS(cGenericFullBodyAnimationProfile, CD2_SIZE(cGenericFullBodyAnimationProfile, 0x40))
    };
}

#endif
