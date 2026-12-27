// STAND-IN, names ours: CD2 0x827D9970, which draws a quad over the whole render target with a shader. Its 21 callers are the
// post effects (god rays, noise volumes, outlines, tone mapping); the parameters after the textures are not recovered: most
// callers pass 1.0f, 0xFFFF, 0 and 0.
#ifndef VFX_SCREENQUAD_H
#define VFX_SCREENQUAD_H

#include <xtl.h>

namespace VFX
{
    class cShader;

    void DrawScreenQuad(cShader *pShader, D3DTexture *pTexture, D3DTexture *pTexture2, float f, unsigned int nFlags, int n5, int n6);
}

#endif
