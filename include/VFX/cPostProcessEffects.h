// VFX::cPostProcessEffects (Crackdown 2): the post-process effect list's interface. Name, virtual order and the static
// GetInstance/DestroyInstance from RuffKing (VFX/cPostProcessEffects.h). CD2's table 0x8214D8C0 is [deleting destructor
// 0x827A5170 (it only restores the table, so the destructor is inline and empty), the shared empty body 0x82580578,
// return 0 (0x8288FB78) twice]: the base gives Render an empty body and AddEffect/RemoveEffect a zero result. Render
// takes an argument in CD2, which cPostProcessEffectsImpl::Render (0x827A5050) hands to each effect.
#ifndef VFX_CPOSTPROCESSEFFECTS_H
#define VFX_CPOSTPROCESSEFFECTS_H

namespace VFX
{
    class cPostProcessEffect;

    class cPostProcessEffects
    {
    public:
        virtual ~cPostProcessEffects() {}
        // CD2 0x827A51B8: creates the cPostProcessEffectsImpl singleton on first use.
        static cPostProcessEffects *GetInstance();
        virtual void Render(void *pView) {}
        virtual int AddEffect(cPostProcessEffect *) { return 0; }
        virtual int RemoveEffect(cPostProcessEffect *) { return 0; }
    };
}

#endif // VFX_CPOSTPROCESSEFFECTS_H
