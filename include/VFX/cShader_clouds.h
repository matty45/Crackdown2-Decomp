// VFX::cShader_Clouds: STAND-IN (RuffKing's and Burn's cShader_clouds.h). CD2's shader base is 0x64 bytes where theirs is
// 0x20, which moves the vertex shader's constants to 0x70 and the pixel shader's to 0x170; m_fAlphaScale is their
// PSParams::m_fAlphaScale (0xE0), which CD2's god rays store at 0x250 (0x827980A0).
#ifndef VFX_CSHADER_CLOUDS_H
#define VFX_CSHADER_CLOUDS_H

#include <xtl.h>
#include <xnamath.h>
#include "VFX/cDefinedShader.h"
#include "cd2/layout.h"

namespace VFX
{
    struct cShader_Clouds_Base_Traits
    {
        static const char *GetFileName();
        static const char *GetVSEntry();
        static const char *GetPSEntry();
        static const char *GetDefines();
    };

    class cShader_Clouds : public cDefinedShader<cShader_Clouds_Base_Traits>
    {
    public:
        // CD2 0x827B20C0, which takes the camera's matrix as well: with bOnlyAlpha for the god rays, without for the sky.
        void Render(const XMMATRIX &mCamera, int bOnlyAlpha);

        unsigned char m_unmodelled64[0x250 - 0x64];
        float m_fAlphaScale;    // 0x250

        CD2_LAYOUT_CHECKS(cShader_Clouds,
            CD2_OFFSET(cShader_Clouds, m_fAlphaScale, 0x250))
    };
}

#endif
