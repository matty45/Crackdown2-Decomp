// STAND-IN, names ours: the renderer's textures of the scene, CD2 0x8380116C (a pointer), one for each tiling mode.
// cGodRaysManager::Render (0x82797D58) resolves into the texture at 0xBC and reads the depth from one of those after it.
#ifndef RENDERER_RENDERTARGETS_H
#define RENDERER_RENDERTARGETS_H

#include <xtl.h>
#include "Renderer/Tiling.h"
#include "cd2/layout.h"

struct tRenderTargets
{
    unsigned char m_unmodelled0[0xB8];
    int m_nDepthTexture;            // 0xB8: how far a scene's depth texture is behind the one after its colour texture
    D3DTexture m_Textures[4];       // 0xBC: how many is not recovered

    CD2_LAYOUT_CHECKS(tRenderTargets,
        CD2_OFFSET(tRenderTargets, m_nDepthTexture, 0xB8)
        CD2_OFFSET(tRenderTargets, m_Textures, 0xBC))
};

extern tRenderTargets *g_pRenderTargets;

#endif
