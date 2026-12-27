// STAND-IN: the class is in neither reference build. CD2's constructor (0x8279A8D0) installs its own
// vtable 0x8214D62C at +0 (slot 0 is the deleting destructor 0x8279AB68, which calls 0x8279ABB8) and calls no base
// constructor; RetNoiseVolumesManager (0x8279D9F0) allocates 0xAA0 bytes for it. The 16 NoiseVolume
// records at +4 and the count at +0x584 come from the constructor's 16-iteration initialiser loop and
// from the loader 0x8279BBB8; the seed at +0xA8C is stored by 0x8279AC30 (0x77653F) and passed to
// srand by 0x8279BCC8. The rest is opaque; the names are descriptive.
#ifndef unknown_cNoiseVolumesManager_H
#define unknown_cNoiseVolumesManager_H

#include "cd2/layout.h"
#include "unknown/NoiseVolume.h"
#include "unknown/NoiseVolumeMesh.h"
#include "unknown/cRenderCallbackBase.h"

namespace VFX
{
    class cShader;
}

namespace unknown
{
    struct NoiseTexture;

    struct cNoiseVolumesManager : public cRenderCallbackBase
    {
        // CD2 0x8279A8D0.
        cNoiseVolumesManager();
        // CD2 0x8279ABB8 (its deleting destructor 0x8279AB68 calls it): destroys the meshes.
        virtual ~cNoiseVolumesManager();
        // CD2 0x8279D118, slot 1 (see cRenderCallbackBase).
        virtual void Render(void *pView);

        // CD2 0x8279AC30: fills the noise texture, creates the shaders and the two meshes.
        bool Initialize();
        // CD2 0x8279AF78 frees these in reverse order; 0x8279B080 creates them.
        void TermNoiseTextures();

        NoiseVolume m_Volumes[16];
        int m_nVolumeCount;
        NoiseVolumeMesh m_Meshes[2];                // 0x588
        VFX::cShader *m_pNoiseShaders[5];           // 0x5A8: one to five octaves
        VFX::cShader *m_pPassThroughShader;         // 0x5BC
        VFX::cShader *m_pEdgeDetectShader;          // 0x5C0
        VFX::cShader *m_pFogComposeShader;          // 0x5C4
        VFX::cShader *m_pFogComposeEdgeShader;      // 0x5C8
        VFX::cShader *m_pRestoreDepthShader;        // 0x5CC
        int m_n5D0;
        NoiseTexture *m_pTexture0;                  // 0x5D4
        NoiseTexture *m_pTexture1;                  // 0x5D8
        NoiseTexture *m_pTexture2;                  // 0x5DC
        int m_n5E0;
        NoiseVolume m_BlendedVolumes[13];           // 0x5E4: Initialize (0x8279AC30) copies the first volume to the first
        float m_fA5C[3];                            // from here to the end: what the constructor stores
        float m_fA68[3];
        float m_fA74;
        float m_fA78;
        float m_fA7C[3];
        float m_fA88;
        int m_nNoiseSeed;                           // 0xA8C
        int m_nA90;
        int m_nA94;
        int m_nA98;
        int m_nA9C;

        CD2_LAYOUT_CHECKS(cNoiseVolumesManager,
            CD2_SIZE(cNoiseVolumesManager, 0xAA0)
            CD2_OFFSET(cNoiseVolumesManager, m_Volumes, 0x4)
            CD2_OFFSET(cNoiseVolumesManager, m_nVolumeCount, 0x584)
            CD2_OFFSET(cNoiseVolumesManager, m_Meshes, 0x588)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture0, 0x5D4)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture1, 0x5D8)
            CD2_OFFSET(cNoiseVolumesManager, m_pTexture2, 0x5DC)
            CD2_OFFSET(cNoiseVolumesManager, m_nNoiseSeed, 0xA8C))
    };
}

#endif
