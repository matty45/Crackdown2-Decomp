// The shaders of cGodRaysControl.cpp. No reference build has these shaders, so the names are ours; the file, entries
// and defines are what CD2 passes to the compiler for each.
#ifndef VFX_CGODRAYSSHADERS_H
#define VFX_CGODRAYSSHADERS_H
#include <xtl.h>
#include <xnamath.h>
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(GodRaysAddRays, "d:\\VFX\\shader_GodRays.fx", "PassThroughVS", "AddRaysPS", 0)
    DEFINE_SHADER(GodRaysRestoreDepth, "d:\\VFX\\shader_GodRays.fx", "PassThroughVS", "RestoreDepthPS", 0)
    DEFINE_SHADER(GodRaysRadialBlur, "d:\\VFX\\shader_GodRays.fx", "PassThroughVS", "RadialBlurPS", 0)
    DEFINE_SHADER(GodRaysPassThrough, "d:\\VFX\\shader_GodRays.fx", "PassThroughVS", "PassThroughPS", 0)

    // CD2 0x82796BF8 and 0x82797560, names ours: draw with the shaders that restore the depth and blur the rays.
    void RestoreGodRaysDepth(cShader *pShader, D3DTexture *pDepthTexture);
    void BlurGodRays(cShader *pShader, const D3DXVECTOR2 &vCentre, D3DTexture *pTexture);

    // The rays' shader keeps the texture it draws them with.
    struct cShader_GodRaysRaysRect_Traits
    {
        static const char *GetFileName() { return "d:\\VFX\\shader_GodRays.fx"; }
        static const char *GetVSEntry() { return "RaysRectVS"; }
        static const char *GetPSEntry() { return "RaysRectPS"; }
        static const char *GetDefines() { return 0; }

        // CD2 0x82797168: draws a quad of the given size around the sun.
        static void Draw(cDefinedShader<cShader_GodRaysRaysRect_Traits> *pShader, const XMMATRIX &mCamera,
            const D3DXVECTOR3 &vSun, const D3DXVECTOR3 &vSize, float fAlpha);

        D3DTexture *m_pTexture;
    };
    typedef cDefinedShader<cShader_GodRaysRaysRect_Traits> cShader_GodRaysRaysRect; // 0x68 bytes, the texture at 0x64
}
#endif
