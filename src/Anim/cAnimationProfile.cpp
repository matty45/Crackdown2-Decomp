// Anim/cAnimationProfile.cpp: RuffKing's Libraries/Shared/Animation/cAnimationProfile.cpp.
// Animation-profile factories, runtime type queries and compact sequence setters.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "Anim/cSpecificAnimationProfile.h"
#include "Anim/cAnimationProfile.h"
#include "fun_runtime/allocator_impl.h"

namespace Anim
{
    RWS::CAttributeHandler *cSpecificAnimationProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cSpecificAnimationProfile;
    }

    const char *cSpecificAnimationProfile::RetClassName() const
    {
        return "cSpecificAnimationProfile";
    }

    const Fun_Runtime::cClass &cAnimationProfile::RetClass() const
    {
        return *ms_pcAnimationProfileClass;
    }

    bool cAnimationProfile::IsA(const Fun_Runtime::cClass &testClass) const
    {
        return ms_pcAnimationProfileClass->IsA(testClass);
    }

    RWS::CAttributeHandler *cAnimationProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cAnimationProfile;
    }

    const char *cAnimationProfile::RetClassName() const
    {
        return "cAnimationProfile";
    }

    cSpecificAnimationProfile::cSpecificAnimationProfile()
    {
    }

    void cSpecificAnimationProfile::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        RWS::CAttributeCommandIterator it(attr, "cSpecificAnimationProfile");
        while (!it.IsFinished())
        {
            if (it->GetCommandId() == 0)
                ReplaceLinkedMsg(m_Msg_Return_Self, it->GetAs_char_ptr(), "return cSpecificAnimationProfile*");
            ++it;
        }
    }

    void cSpecificAnimationProfile::SetRawAnimation(eActionType eType, unsigned int animIndex, int animID)
    {
        m_AnimSequenceList[eType][animIndex].SetAnimID(animID);
    }

    void cSpecificAnimationProfile::SetRateMultiplier(eActionType eType, unsigned int animIndex, float rate)
    {
        m_AnimSequenceList[eType][animIndex].SetRateMultiplier(rate);
    }

    void cSpecificAnimationProfile::SetBlendTime(eActionType eType, unsigned int animIndex, float blendTime)
    {
        m_AnimSequenceList[eType][animIndex].SetBlendToTime(blendTime);
    }

    void cSpecificAnimationProfile::SetEndBehavior(eActionType eType, unsigned int animIndex, eEndBehavior behavior)
    {
        m_AnimSequenceList[eType][animIndex].SetEndBehaviour(behavior);
    }

    const cAnimData *cAnimationProfile::RetAnimDataRaw(eActionType eType, unsigned int animID) const
    {
        const cAnimationProfile *pProfile = this;
        const HAnimDataList *pList = 0;
        const cAnimData *result = 0;
        for (;;)
        {
            result = 0;
            pList = &pProfile->m_AnimDataList[eType];
            HAnimDataList::const_iterator it = pList->find(animID);
            if (it != pList->end())
            {
                result = &it->second;
                if (result && result->m_pRawData)
                    return result;
            }
            if (!pProfile->m_pParent)
                break;
            pProfile = static_cast<const cAnimationProfile *>(pProfile->m_pParent);
        }
        for (HAnimDataList::const_iterator it = pList->begin(); it != pList->end(); ++it)
        {
            const cAnimData *pData = &it->second;
            if (pData->m_pRawData)
                return pData;
        }
        return result;
    }

    const cSpecificAnimationProfile *cAnimationProfile::RetSpecificAnimationProfile(etAnimHandlers handler) const
    {
        if (m_pSpecificProfiles[handler])
            return m_pSpecificProfiles[handler];
        if (m_pParent)
            return static_cast<const cAnimationProfile *>(m_pParent)->RetSpecificAnimationProfile(handler);
        return 0;
    }

    cSpecificAnimationProfile *cAnimationProfile::RetSpecificAnimationProfile(etAnimHandlers handler)
    {
        if (m_pSpecificProfiles[handler])
            return m_pSpecificProfiles[handler];
        if (m_pParent)
            return const_cast<cSpecificAnimationProfile *>(
                static_cast<const cAnimationProfile *>(m_pParent)->RetSpecificAnimationProfile(handler));
        return 0;
    }
}
