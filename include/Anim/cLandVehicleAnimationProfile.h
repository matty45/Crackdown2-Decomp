#ifndef Anim_cLandVehicleAnimationProfile_H
#define Anim_cLandVehicleAnimationProfile_H

#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cLandVehicleProfileData.h"

namespace Anim
{
    // RuffKing's bases (cLandVehicleHandler.h); size 0x40 from the registrar. CD2's MakeNew (0x82506C48) stores the
    // profile-data table 0x821107B0 at +0x3C before and after installing this class's tables (primary 0x821107B4).
    class cLandVehicleAnimationProfile : public cSpecificAnimationProfile, public cLandVehicleProfileData
    {
    public:
        // __forceinline: CD2 inlines this constructor into MakeNew over cSpecificAnimationProfile's out-of-line
        // constructor (0x824E00A8).
        __forceinline cLandVehicleAnimationProfile(const RWS::CAttributePacket &)
            : cLandVehicleProfileData(static_cast<cSpecificAnimationProfile &>(*this)) {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // Inline in RuffKing; CD2's copy (0x82226478, slot 1) was kept from another object.
        virtual void HandleAttributes(const RWS::CAttributePacket &attr)
        {
            cSpecificAnimationProfile::HandleAttributes(attr);
            cLandVehicleProfileData::HandleAttributeData(*this, attr);
        }

        CD2_LAYOUT_CHECKS(cLandVehicleAnimationProfile, CD2_SIZE(cLandVehicleAnimationProfile, 0x40))
    };
}

#endif
