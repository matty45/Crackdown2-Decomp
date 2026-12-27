// STAND-IN: Anim::cProfileDataStand, named by RuffKing's cAnimHandlerStand.h, with its members (0x24 bytes, as CD2's
// complete 0x60-byte profile leaves after cSpecificAnimationProfile). CD2's profile-data table 0x82110E80 holds its
// HandleAttributeData (0x823C4D08, in another object). The profile's factory (0x825149F0) sets the three step-round
// values to CONST_FLOAT_1, as cProfileDataPropCarryNPC's does.
#ifndef ANIM_CPROFILEDATASTAND_H
#define ANIM_CPROFILEDATASTAND_H
#include "Anim/cAnimProfileData.h"
#include "fun_runtime/class.h"
namespace Anim
{
    class cProfileDataStand : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory, copying CONST_FLOAT_1 separately into each field.
        __forceinline cProfileDataStand(cSpecificAnimationProfile &profile)
            : cAnimProfileData(profile), m_fStepRoundMinPlaybackRate(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1),
              m_fStepRoundMaxPlaybackRate(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1),
              m_fStepRoundRotationSpeed(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &);
        unsigned short m_nMinStands;
        unsigned short m_nMaxStands;
        unsigned short m_nIdleWeighting1;
        unsigned short m_nIdleWeighting2;
        unsigned short m_nIdleWeighting3;
        float m_fStepRoundMinPlaybackRate;
        float m_fStepRoundMaxPlaybackRate;
        float m_fStepRoundRotationSpeed;
        float m_fRoundToStandBlendTime;
        bool m_bCanDo180Turn;
        CD2_LAYOUT_CHECKS(cProfileDataStand,
            CD2_SIZE(cProfileDataStand, 0x24)
            CD2_OFFSET(cProfileDataStand, m_fStepRoundMinPlaybackRate, 0x10)
            CD2_OFFSET(cProfileDataStand, m_bCanDo180Turn, 0x20))
    };
}
#endif
