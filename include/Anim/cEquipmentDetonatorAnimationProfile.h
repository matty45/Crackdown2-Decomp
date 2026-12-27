#ifndef Anim_cEquipmentDetonatorAnimationProfile_H
#define Anim_cEquipmentDetonatorAnimationProfile_H

#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cProfileDataEquipmentDetonator.h"

namespace Anim
{
    // RuffKing's bases and members (cAnimHandlerEquipmentDetonator.h); size 0x40 from the registrar. CD2's MakeNew
    // (0x82512CC0) stores the profile-data table 0x82110C48 at +0x3C for both the data base and this class's data
    // subobject: the class does not override HandleAttributeData.
    class cEquipmentDetonatorAnimationProfile : public cSpecificAnimationProfile, public cProfileDataEquipmentDetonator
    {
    public:
        // __forceinline: CD2 inlines this constructor into MakeNew over cSpecificAnimationProfile's out-of-line
        // constructor (0x824E00A8).
        __forceinline cEquipmentDetonatorAnimationProfile(const RWS::CAttributePacket &)
            : cProfileDataEquipmentDetonator(static_cast<cSpecificAnimationProfile &>(*this)) {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void HandleAttributes(const RWS::CAttributePacket &);

        CD2_LAYOUT_CHECKS(cEquipmentDetonatorAnimationProfile, CD2_SIZE(cEquipmentDetonatorAnimationProfile, 0x40))
    };
}

#endif
