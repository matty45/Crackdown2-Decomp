// PHYSICS::cLaunchPad (Crackdown 2): name, base (RWS::CEventHandler, virtual destructor in slot 0), members and their
// order from RuffKing's Physics/LaunchPad/cLaunchPad.h; CD2's constructor (0x8232C168) sets every one of them at the
// offsets below. CD2's cGameObject is larger (0x90 bytes), and two flags follow, whose names are ours. CD2's
// cLaunchPadLocation::MakeNew (0x82714020) allocates 0x1A0 bytes and calls the constructor with only the object; its
// destructor releases the pad through virtual slot 0 (the deleting destructor).
#ifndef PHYSICS_CLAUNCHPAD_H
#define PHYSICS_CLAUNCHPAD_H

#include "Audio/cGameObject.h"
#include "cd2/layout.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/vec3.h"
#include "rws/eventhandler.h"

class hkAabbPhantom;

namespace VFX { class cParticleEffectInstance; }

namespace PHYSICS
{
    class cBody;

    class cLaunchPad : public RWS::CEventHandler
    {
    public:
        cLaunchPad();
        virtual ~cLaunchPad();
        // RuffKing's name; CD2's TickJumpPadActivation (0x82468210) calls it with 0.0f (0x82713460).
        void Activate(float fDelay = 0.0f);
        // RuffKing's name; cLaunchPadLocation's jump-pad list deactivation calls it (CD2 0x8225C508).
        void Deactivate();
        // RuffKing overrides the event handler; CD2 body not identified.
        virtual void HandleEvents(RWS::CMsg &);

    private:
        Fun_Runtime::Vec3 m_vLaunchPos;
        Fun_Runtime::Vec3 m_vTargetPos;
        float m_fHeight;
        Fun_Runtime::cSafeDeletablePointer<cBody> m_pIgnore;
        VFX::cParticleEffectInstance *m_pVFXLaunch;
        VFX::cParticleEffectInstance *m_pVFXTarget;
        VFX::cParticleEffectInstance *m_pVFXTrail;
        hkAabbPhantom *m_pPhantom;
        float m_fTrailEndTime;
        float m_fPadDrawDistanceCampaign;
        float m_fPadDrawDistancePVP;
        float m_fPadFadeOutTime;
        float m_fPadFadeInTime;
        bool bStallingBeforeRestart;
        Audio::cGameObject m_LaunchPadAudio;
        Audio::cGameObject m_LaunchPadTracerAudio;
        bool m_bFlag190; // the constructor leaves it unset
        bool m_bFlag191;

        CD2_LAYOUT_CHECKS(cLaunchPad,
            CD2_SIZE(cLaunchPad, 0x1A0)
            CD2_OFFSET(cLaunchPad, m_vLaunchPos, 0x10)
            CD2_OFFSET(cLaunchPad, m_vTargetPos, 0x20)
            CD2_OFFSET(cLaunchPad, m_fHeight, 0x30)
            CD2_OFFSET(cLaunchPad, m_pIgnore, 0x34)
            CD2_OFFSET(cLaunchPad, m_pVFXLaunch, 0x44)
            CD2_OFFSET(cLaunchPad, m_pPhantom, 0x50)
            CD2_OFFSET(cLaunchPad, m_fPadFadeInTime, 0x64)
            CD2_OFFSET(cLaunchPad, bStallingBeforeRestart, 0x68)
            CD2_OFFSET(cLaunchPad, m_LaunchPadAudio, 0x70)
            CD2_OFFSET(cLaunchPad, m_LaunchPadTracerAudio, 0x100)
            CD2_OFFSET(cLaunchPad, m_bFlag191, 0x191))
    };
}

#endif // PHYSICS_CLAUNCHPAD_H
