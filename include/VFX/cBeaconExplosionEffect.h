// VFX::cBeaconExplosionEffect (Crackdown 2): from RuffKing's cBeaconExplosionEffect.h. Base cPostProcessEffect
// (0xC bytes, ten virtual slots); CD2's table 0x8215539C puts Initialize at slot 1 and OnRemove at slot 3.
// Field offsets are confirmed by CD2's functions: 0x54 (Initialize/OnRemove), 0x50, 0x24, 0x2C, 0x30, 0x2D, 0x2E
// (0x82805378) and 0xC, 0x10, 0x1C, 0x20 (0x82805798).
#ifndef VFX_CBEACONEXPLOSIONEFFECT_H
#define VFX_CBEACONEXPLOSIONEFFECT_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"
#include "VFX/cPostProcessEffect.h"

namespace VFX
{
    class cShader;

    class cBeaconExplosionEffect : public cPostProcessEffect
    {
    public:
        // RuffKing's name; CD2 expands it in the game's start-up code (0x825D1478, at 0x825D22B4).
        static void Create();
        // CD2 0x828052B8: slot 1.
        virtual int Initialize();
        // CD2 0x82805320: slot 3.
        virtual void OnRemove();

        float m_fMaxDesaturation;          // 0xC
        float m_fMaxScreenShakeSpeed;      // 0x10
        float m_fInnerFadeDistance;        // 0x14
        float m_fOuterFadeDistance;        // 0x18
        float m_fMaxShakeDistance;         // 0x1C
        float m_fMaxColourInputFrac;       // 0x20
        float m_fTint1Intensity;           // 0x24
        float m_fTint2Intensity;           // 0x28
        unsigned long m_colTint;           // 0x2C
        unsigned long m_colTint2;          // 0x30
        float m_fDistortAlpha;             // 0x34
        int m_iDistortPixelsW;             // 0x38
        int m_iDistortPixelsH;             // 0x3C
        Fun_Runtime::Vec3 m_vBeaconPosition; // 0x40
        float m_fCurrentStateProgress;     // 0x50
        unsigned long m_dwSavedSlot;       // 0x54
        float m_fDistortTimeScaleW;        // 0x58
        float m_fDistortTimeScaleH;        // 0x5C
        float m_fDistortTimeAdd;           // 0x60
        float m_fCurrentDistortFrac;       // 0x64
        int m_nState;                      // 0x68

        static cShader *ms_pPassThroughAlpha; // CD2 0x83801538

        CD2_LAYOUT_CHECKS(cBeaconExplosionEffect,
            CD2_SIZE(cBeaconExplosionEffect, 0x70)
            CD2_OFFSET(cBeaconExplosionEffect, m_fMaxColourInputFrac, 0x20)
            CD2_OFFSET(cBeaconExplosionEffect, m_colTint, 0x2C)
            CD2_OFFSET(cBeaconExplosionEffect, m_vBeaconPosition, 0x40)
            CD2_OFFSET(cBeaconExplosionEffect, m_fCurrentStateProgress, 0x50)
            CD2_OFFSET(cBeaconExplosionEffect, m_dwSavedSlot, 0x54)
            CD2_OFFSET(cBeaconExplosionEffect, m_nState, 0x68))
    };
}

#endif // VFX_CBEACONEXPLOSIONEFFECT_H
