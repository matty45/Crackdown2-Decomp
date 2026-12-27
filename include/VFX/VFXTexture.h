// The effects' texture loader (RuffKing's VFX/VFXTexture.cpp).
#ifndef VFX_VFXTEXTURE_H
#define VFX_VFXTEXTURE_H

#include <xtl.h>

namespace VFX
{
    // CD2 0x827DE3A8: takes the texture from a loaded texture pack, or creates it from the file (tracing
    // "LoadVFXTexture: %s"). RuffKing's has no device parameter.
    HRESULT LoadVFXTexture(D3DDevice *pDevice, const char *fname, D3DTexture **texture);
}

#endif
