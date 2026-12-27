// VFX::cPostProcessEffect (Crackdown 2): STAND-IN. The class comes from the later reference build's
// VFX/cPostProcessEffects.h (RuffKing PDB): ten virtual slots at 0, 4, 8, ... 0x24, then m_bEnabled at +4 and
// m_bRemoveWhenDone at +8, 0xC bytes. CD2 agrees: VFX::cBeaconExplosionEffect's fields start at 0xC (ref header) and
// its tables' slot 9 (offset 0x24) holds 0x828050C8, which stores its integer argument to +8.
#ifndef VFX_CPOSTPROCESSEFFECT_H
#define VFX_CPOSTPROCESSEFFECT_H

#include "cd2/layout.h"

namespace VFX
{
    class cPostProcessEffect
    {
    public:
        virtual ~cPostProcessEffect();
        virtual int Initialize();
        virtual void Destroy();
        virtual void OnRemove();
        // CD2 takes an argument here: cPostProcessEffectsImpl::Render (0x827A5050) passes its own to this slot.
        virtual int Render(void *pView);
        virtual int Update();
        virtual int IsEnabled();
        virtual void SetEnabled(int const bEnabled);
        virtual int IsRemoveWhenDone();
        // CD2 0x828050C8 (slot 9 of the beacon-explosion tables 0x82155374/0x8215539C): stores the flag at +8.
        virtual void SetRemoveWhenDone(int const bDelete);

        int m_bEnabled;           // 0x4
        int m_bRemoveWhenDone;    // 0x8

        CD2_LAYOUT_CHECKS(cPostProcessEffect,
            CD2_SIZE(cPostProcessEffect, 0xC)
            CD2_OFFSET(cPostProcessEffect, m_bEnabled, 0x4)
            CD2_OFFSET(cPostProcessEffect, m_bRemoveWhenDone, 0x8))
    };
}

#endif // VFX_CPOSTPROCESSEFFECT_H
