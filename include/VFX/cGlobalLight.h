// VFX::cGlobalLight (Crackdown 2): STAND-IN. Name, flag enum and member names from RuffKing's
// VFX/cGlobalLightManager.h (size 0x80, virtual destructor at slot 0, m_nOcclusionIndex at 0x78, m_nFlags at 0x7B).
// CD2 evidence: SetOccluded (0x827FB518) reads the short at 0x78 and the occluded-light add/remove helpers
// (0x827FC2F0/0x827FC3B0) store it there; cVehicle::IsLightActive (0x826DE018) tests bit 1 (eLP_Damaged) of the byte
// at 0x7B. The matrix aligns the class to 16 bytes, so its first field is at 0x10.
#ifndef VFX_CGLOBALLIGHT_H
#define VFX_CGLOBALLIGHT_H

#include "cd2/layout.h"
#include "VFX/cAfterlightBase.h"
#include "GameRenderer/cFrame.h"
#include "fun_runtime/mtx.h"

namespace VFX
{
    class cGlobalLight
    {
    public:
        // CD2's occlusion helpers in cGlobalLightManager write m_nOcclusionIndex (0x827FC2F0) and read it (0x827FC3B0).
        friend class cGlobalLightManager;
        // CD2 0x827FC650 reads the afterlight pointer and type; the function is free in CD2 (no manager `this`).
        friend bool RemoveGlobalLight(cGlobalLight *pLight);
        enum etLightParams
        {
            eLP_On = (1 << 0),
            eLP_Damaged = (1 << 1),
            eLP_PulsingUp = (1 << 2),
            eLP_FadeIn = (1 << 3),
            eLP_FadeOut = (1 << 4),
            eLP_FadedOut = (1 << 5),
            eLP_CanRender = (1 << 6),
        };
        virtual ~cGlobalLight();
        void SetOccluded(bool bOccluded);
        // CD2 0x827FB598: switches the light on/off and reinitializes its afterlight state.
        void SetMode(unsigned char nMode);
        // CD2 0x827FB6B0: re-terminates and rebuilds the afterlight when the light type changes.
        void SetType_ReInit(char nType);
        // CD2 0x827FC5C0: builds the afterlight and appends the light to the manager's list.
        bool Init();
        // CD2 0x827FB730: stores 0xFFRRGGBB and forwards the colour to the afterlight.
        void SetColour(unsigned char r, unsigned char g, unsigned char b);
        // CD2 0x827FB808: starts a fade-in over fFadeDuration seconds.
        void FadeIn(float fFadeDuration);
        // RuffKing's; CD2 0x827FB3F8 stores m_fAlphaPercent and forwards the scaled alpha to the afterlight.
        void SetAlphaPercent(float fAlpha);
        // Inline in CD2: SetOccluded materialises this test twice. 512 is the occlusion-slot count
        // (RuffKing's m_aOcclusionData[512]; CD2's search loop in 0x827FC2F0 stops at 512).
        bool IsOccluded() { return m_nOcclusionIndex >= 0 && m_nOcclusionIndex < 512; }
        bool IsFadingOut() const { return (m_nFlags & eLP_FadeOut) != 0; }
        // Inlined by CD2 into cVehicle::IsLightActive.
        bool IsDamaged() const { return (m_nFlags & eLP_Damaged) != 0; }
        // Inlined by CD2 into cCWFirearm's light-attachment queries (0x82618118, 0x826181C8), through
        // cLightAttachment::IsActive.
        bool IsOn() const { return (m_nFlags & eLP_On) != 0; }
        // RuffKing declares it; inlined by CD2 into cLandVehicle::ResetDamagedLights (0x826C5770).
        void ResetDamage() { m_nFlags &= ~eLP_Damaged; }
        // RuffKing's (the first out of line there); CD2 expands both into cProp's InitAttachedLights (0x8272C058).
        void SetParentFrame(const cFrame &frame) { m_ParentFrame = frame; }
        void SetTransform(const Fun_Runtime::Mtx &transform) { m_Transform = transform; }
        // RuffKing's, out of line there and without the afterlight; CD2 expands both into cGlobalLightManager::GetLight
        // (0x827FBFC8). The first one's name is ours, because CD2's Init (0x827FC5C0) builds the afterlight.
        void Reset()
        {
            m_pAfterLightBase = 0;
            m_nType = -1;
            m_nOcclusionIndex = -1;
            m_fScalePercent = 1.0f;
            m_fAlphaPercent = 1.0f;
            m_Transform = Fun_Runtime::IdentityMtx;
            m_ParentFrame = cFrame_Invalid;
            m_Colour = 0;
            m_nFlags = 0;
            m_nFadeDuration = 0;
            m_nCurrentFadeTime = 0;
        }
        void SetType(char nType) { m_nType = nType; }

    protected:
        cFrame m_ParentFrame;                   // 0x10
        Fun_Runtime::Mtx m_Transform;           // 0x20
        unsigned long m_Colour;                 // 0x60
        cAfterlightBase *m_pAfterLightBase;     // 0x64
        float m_fScalePercent;                  // 0x68
        float m_fAlphaPercent;                  // 0x6C
        float m_fPulseScale;                    // 0x70
        unsigned int m_nToDDelayTime;           // 0x74
        short m_nOcclusionIndex;                // 0x78
        char m_nType;                           // 0x7A
        unsigned char m_nFlags;                 // 0x7B
        unsigned short m_nFadeDuration;         // 0x7C
        unsigned short m_nCurrentFadeTime;      // 0x7E

        CD2_LAYOUT_CHECKS(cGlobalLight,
            CD2_SIZE(cGlobalLight, 0x80)
            CD2_OFFSET(cGlobalLight, m_ParentFrame, 0x10)
            CD2_OFFSET(cGlobalLight, m_Transform, 0x20)
            CD2_OFFSET(cGlobalLight, m_Colour, 0x60)
            CD2_OFFSET(cGlobalLight, m_pAfterLightBase, 0x64)
            CD2_OFFSET(cGlobalLight, m_fPulseScale, 0x70)
            CD2_OFFSET(cGlobalLight, m_nOcclusionIndex, 0x78)
            CD2_OFFSET(cGlobalLight, m_nType, 0x7A)
            CD2_OFFSET(cGlobalLight, m_nFlags, 0x7B)
            CD2_OFFSET(cGlobalLight, m_nFadeDuration, 0x7C)
            CD2_OFFSET(cGlobalLight, m_nCurrentFadeTime, 0x7E))
    };
}

#endif // VFX_CGLOBALLIGHT_H
