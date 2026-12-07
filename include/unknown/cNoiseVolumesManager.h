// STAND-IN: the class is in neither reference build. CD2's constructor (0x8279A8D0) installs its own
// vtable 0x8214D62C at +0 (slot 0 is the deleting destructor body at 0x8279ABB8) and calls no base
// constructor; RetNoiseVolumesManager (0x8279D9F0) allocates 0xAA0 bytes for it. The 16 NoiseVolume
// records at +4 and the count at +0x584 come from the constructor's 16-iteration initialiser loop and
// from the loader 0x8279BBB8; the seed at +0xA8C is stored by 0x8279AC30 (0x77653F) and passed to
// srand by 0x8279BCC8. The rest is opaque; the names are descriptive.
#ifndef unknown_cNoiseVolumesManager_H
#define unknown_cNoiseVolumesManager_H

#include "cd2/layout.h"
#include "unknown/NoiseVolume.h"

namespace unknown
{
    struct NoiseTexture;

    struct cNoiseVolumesManager
    {
        virtual ~cNoiseVolumesManager();

        // CD2 0x8279AF78 frees these in reverse order; 0x8279B080 creates them.
        void TermNoiseTextures();

        NoiseVolume m_Volumes[16];
        int m_nVolumeCount;
        unsigned char m_unmodelled[0x5D4 - 0x588];
        NoiseTexture *m_pTexture0;                  // 0x5D4
        NoiseTexture *m_pTexture1;                  // 0x5D8
        NoiseTexture *m_pTexture2;                  // 0x5DC
        unsigned char m_unmodelled2[0xA8C - 0x5E0];
        int m_nNoiseSeed;
        unsigned char m_unmodelledTail[0xAA0 - 0xA90];

        CD2_LAYOUT_CHECKS(cNoiseVolumesManager,
            CD2_SIZE(cNoiseVolumesManager, 0xAA0)
            CD2_OFFSET(cNoiseVolumesManager, m_Volumes, 0x4)
            CD2_OFFSET(cNoiseVolumesManager, m_nVolumeCount, 0x584)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture0, 0x5D4)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture1, 0x5D8)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture2, 0x5DC)
            CD2_OFFSET(cNoiseVolumesManager, m_nNoiseSeed, 0xA8C))
    };
}

#endif
