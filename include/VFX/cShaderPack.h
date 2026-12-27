// VFX::cShaderPack (Crackdown 2): a file of compiled shaders, found by their hash. RuffKing's VFX/ShaderFile.h, whose names
// and layout these are; CD2's lookups (0x827DCA10, 0x827DCAE8) read the two counts at 0 and 4 and the tables at 0x14 and
// 0x18, so CD2's header or first table pointer lies 4 bytes later than RuffKing's: STAND-IN, without the fields.
#ifndef VFX_CSHADERPACK_H
#define VFX_CSHADERPACK_H

#include <xtl.h>

namespace VFX
{
    class cShaderPack
    {
    public:
        // CD2 0x827DCA10 and 0x827DCAE8: a reference to the shader with that hash, or null.
        D3DVertexShader *GetVertexShader(unsigned int hash) const;
        D3DPixelShader *GetPixelShader(unsigned int hash) const;
    };
}

#endif
