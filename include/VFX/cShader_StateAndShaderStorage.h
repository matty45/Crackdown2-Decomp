// VFX::cShader_StateAndShaderStorage: STAND-IN. RuffKing's and Burn's name for the object that keeps the device's samplers
// and shaders while the sky is drawn and puts them back when it goes out of scope (cshader_stateandshaderstorage.h,
// renderstateutil.h). CD2's constructor (0x827B89E0) and destructor (0x827B8AA8) are out of line in cSkyDome.cpp's range;
// they handle the two samplers at 0x00 and 0x18 and the shaders at 0x30 as the references' do, then eight words of
// render state, which the references' class does not have.
#ifndef VFX_CSHADER_STATEANDSHADERSTORAGE_H
#define VFX_CSHADER_STATEANDSHADERSTORAGE_H

#include <xtl.h>
#include "cd2/layout.h"

namespace VFX
{
    struct SamplerState
    {
        D3DBaseTexture *Texture;
        unsigned long MipFilter;
        unsigned long MinFilter;
        unsigned long MagFilter;
        unsigned long AddressU;
        unsigned long AddressV;
    };

    struct ShaderState
    {
        D3DVertexShader *VShader;
        D3DPixelShader *PShader;
        D3DVertexDeclaration *Decl;
    };

    class cShader_StateAndShaderStorage
    {
    public:
        cShader_StateAndShaderStorage();
        ~cShader_StateAndShaderStorage();

    protected:
        SamplerState m_samplers[2];         // 0x00
        ShaderState m_shader;               // 0x30
        unsigned long m_aRenderStates[8];   // 0x3C, name ours

        CD2_LAYOUT_CHECKS(cShader_StateAndShaderStorage,
            CD2_SIZE(cShader_StateAndShaderStorage, 0x5C)
            CD2_OFFSET(cShader_StateAndShaderStorage, m_shader, 0x30)
            CD2_OFFSET(cShader_StateAndShaderStorage, m_aRenderStates, 0x3C))
    };
}

#endif
