// VFX::cSkyDome: STAND-IN. The members named here and their offsets are Burn's (cSkyDome.h), and CD2's code agrees: Render
// (0x823AD1C0) tests the byte at 0x4C0 and draws the shaders at 0x4AC to 0x4B8.
#ifndef VFX_cSkyDome_H
#define VFX_cSkyDome_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "VFX/cShader_clouds.h"
#include "VFX/cShader_StateAndShaderStorage.h"

namespace VFX
{
    class cSkyDome : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
    public:
        // Out of line: CD2 0x827B8BB0 (MakeNew calls it).
        cSkyDome();

        static cSkyDome *RetInstance()
        {
            return ms_pSkyDome;
        }

        // Burn's name (0x82B88740), without the matrix, and out of line there; CD2 has no copy of its own, only the one
        // expanded in the god rays' Render (0x82798074).
        void RenderCloudsToAlpha(const XMMATRIX &mCamera, float fAlphaScale)
        {
            if (m_enabled)
            {
                cShader_StateAndShaderStorage storage;
                cShader_Clouds *pShader = static_cast<cShader_Clouds *>(m_cloudsShader);
                pShader->m_fAlphaScale = fAlphaScale;
                pShader->Render(mCamera, 1);
            }
        }

    private:
        // CD2 0x8380122C: the constructor (0x827B8BB0) stores its object there.
        static cSkyDome *ms_pSkyDome;

        unsigned char m_unmodelled18[0x4AC - 0x18];
        cShader *m_atmosphereShader;    // 0x4AC
        cShader *m_moonShader;          // 0x4B0
        cShader *m_starsShader;         // 0x4B4
        cShader *m_cloudsShader;        // 0x4B8
        cShader *m_smallCloudsShader;   // 0x4BC
        bool m_enabled;                 // 0x4C0
        unsigned char m_unmodelled4C1[0x4D0 - 0x4C1];

        CD2_LAYOUT_CHECKS(cSkyDome,
            CD2_SIZE(cSkyDome, 0x4D0)
            CD2_OFFSET(cSkyDome, m_cloudsShader, 0x4B8)
            CD2_OFFSET(cSkyDome, m_enabled, 0x4C0))

    };
}

#endif
