// STAND-IN: cProfileDataCrouch is named by cAnimHandlerCrouch.h.
// CD2 0x82520A48 forwards to this base at 0x3C; the verified registrar gives
// the complete profile size 0x5C. Members are RuffKing's (cAnimHandlerCrouch.h, 0x20 bytes as in CD2); the profile's
// factory (0x82520988) sets the three walk values to CONST_FLOAT_0.
#ifndef ANIM_CPROFILEDATACROUCH_H
#define ANIM_CPROFILEDATACROUCH_H
#include "Anim/cAnimProfileData.h"
#include "fun_runtime/class.h"
namespace Anim
{
    class cProfileDataCrouch : public cAnimProfileData
    {
    public:
        // __forceinline: CD2 inlines it into the profile's factory, copying CONST_FLOAT_0 separately into each field.
        __forceinline cProfileDataCrouch(cSpecificAnimationProfile &profile)
            : cAnimProfileData(profile), m_fWalkSpeedToSyncOnGround(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
              m_fWalkMinPlaybackSpeed(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
              m_fWalkMaxPlaybackSpeed(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0) {}
        virtual void HandleAttributeData(cSpecificAnimationProfile &, const RWS::CAttributePacket &);
        float m_fWalkSpeedToSyncOnGround;
        float m_fWalkMinPlaybackSpeed;
        float m_fWalkMaxPlaybackSpeed;
        float m_fTurnSpeedSyncOnGround;
        float m_fTurnMinPlaybackSpeed;
        float m_fTurnMaxPlaybackSpeed;
        float m_fToStandBlendTime;
        CD2_LAYOUT_CHECKS(cProfileDataCrouch,
            CD2_SIZE(cProfileDataCrouch, 0x20)
            CD2_OFFSET(cProfileDataCrouch, m_fWalkSpeedToSyncOnGround, 4)
            CD2_OFFSET(cProfileDataCrouch, m_fToStandBlendTime, 0x1C))
    };
}
#endif
