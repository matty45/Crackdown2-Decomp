// VFX::PFXResource and VFX::ParticleEffectHeader (Crackdown 2): RuffKing's types and names
// (VFX/ParticleSystem/particleeffectdata.h). CD2's SpawnParticleEffect (0x827EB5F8) reads the CPU data's address through
// cParticleEffectResource +0x4 and the header's MaxParticleCount at +0x2C, where RuffKing and Burn have it. The light
// colours and the pointers after CPUIndexDataSize (0xB0 bytes in both builds) are not modelled.
#ifndef VFX_PARTICLEEFFECTDATA_H
#define VFX_PARTICLEEFFECTDATA_H

#include "cd2/layout.h"

namespace VFX
{
    struct PFXResource
    {
        void *CPUData;  // 0x0
        void *GPUData;  // 0x4
    };

    struct ParticleEffectHeader
    {
        unsigned short Flags;               // 0x0
        unsigned short NumNodes;            // 0x2
        unsigned int NumPreRenderers;       // 0x4
        unsigned int NumRenderers;          // 0x8
        unsigned int NumPostRenderers;      // 0xC
        unsigned int NumEmitters;           // 0x10
        unsigned int NumLights;             // 0x14
        unsigned int NumTextures;           // 0x18
        unsigned int NumGPUMeshes;          // 0x1C
        unsigned int NumCPUMeshes;          // 0x20
        unsigned int NumSubMeshes;          // 0x24
        unsigned int NumBoneNames;          // 0x28
        unsigned int MaxParticleCount;      // 0x2C
        unsigned int ParameterTextureSize;  // 0x30
        unsigned int ParameterTexturePitch; // 0x34
        unsigned int GPUVertexDataSize;     // 0x38
        unsigned int GPUIndexDataSize;      // 0x3C
        unsigned int CPUVertexDataSize;     // 0x40
        unsigned int CPUIndexDataSize;      // 0x44

        CD2_LAYOUT_CHECKS(ParticleEffectHeader, CD2_OFFSET(ParticleEffectHeader, MaxParticleCount, 0x2C))
    };
}

#endif // VFX_PARTICLEEFFECTDATA_H
