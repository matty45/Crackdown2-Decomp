// cPostProcessEffectsImpl (Crackdown 2): the implementation behind VFX::cPostProcessEffects. RuffKing declares it at
// global scope with a std::vector of effects; CD2's GetInstance (0x827A51B8) allocates 0x30 bytes, stores this class's
// table 0x8214D8E8, clears the vector at +0x20 and initialises a critical section at +4, which AddEffect (0x827A4F58)
// and Render (0x827A5050) hold while they use the vector (RuffKing's build has no lock). Its deleting destructor
// (0x827A4EE8) frees the vector and restores the base table: the constructor and destructor are inline.
#ifndef VFX_CPOSTPROCESSEFFECTSIMPL_H
#define VFX_CPOSTPROCESSEFFECTSIMPL_H

#include <xtl.h>
#include "fun_runtime/vector.h"
#include "VFX/cPostProcessEffects.h"
#include "cd2/layout.h"

class cPostProcessEffectsImpl : public VFX::cPostProcessEffects
{
public:
    // CD2's GetInstance inlines this constructor (docs/matching-notes.md, Inlining).
    __forceinline cPostProcessEffectsImpl() { RtlInitializeCriticalSection(&m_CriticalSection); }
    // Forced inline: CD2's deleting destructor (0x827A4EE8) contains this body; under LTCG an ordinary inline one is
    // emitted out of line and called.
    virtual __forceinline ~cPostProcessEffectsImpl() {}
    virtual void Render(void *pView);
    virtual int AddEffect(VFX::cPostProcessEffect *pEffect);
    // CD2's table holds 0x821E8B40, an identical body folded from another object.
    virtual int RemoveEffect(VFX::cPostProcessEffect *pEffect);

private:
    // RuffKing's private helper; CD2 expands it in AddEffect.
    unsigned long GetNumEffects() { return m_arrEffects.size(); }

    // Name ours.
    _RTL_CRITICAL_SECTION m_CriticalSection;                    // 0x4
    // RuffKing's name.
    std::vector<VFX::cPostProcessEffect *> m_arrEffects;        // 0x20

    CD2_LAYOUT_CHECKS(cPostProcessEffectsImpl,
        CD2_SIZE(cPostProcessEffectsImpl, 0x30)
        CD2_OFFSET(cPostProcessEffectsImpl, m_CriticalSection, 0x4)
        CD2_OFFSET(cPostProcessEffectsImpl, m_arrEffects, 0x20))
};

#endif // VFX_CPOSTPROCESSEFFECTSIMPL_H
