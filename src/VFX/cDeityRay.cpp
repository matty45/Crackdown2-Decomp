#include "rws/classfactory.h"
#include "VFX/cDeityRay.h"
#include "VFX/cDeityRayShaders.h"
#include "VFX/cShader.h"
#include "Renderer/Display.h"
#include "cd2/memory.h"
#include "fun_runtime/maths.h"
#include <math.h>

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    static const D3DVERTEXELEMENT9 sc_DeityRayVertexElements[] =
    {
        { 0, 0x00, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 0x10, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    static const D3DVERTEXELEMENT9 sc_DeityRayAngleVertexElements[] =
    {
        { 0, 0x00, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 0x10, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        { 0, 0x20, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
        D3DDECL_END()
    };

    const char *cDeityRay::RetClassName() const
    {
        return "cDeityRay";
    }

    static RWS::CClassFactory::CRegistrar cDeityRayRegistrar(
        "cDeityRay", cDeityRay::MakeNew, 0x6b0, false);

    // CD2 0x82791B00: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cDeityRay::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cDeityRay;
    }

    // The texture turns a cosine into its angle (a fraction of a turn) for the pixel shader; the other rows are what the
    // same shader needs of the angle's complements.
    void cDeityRay::InitShaders()
    {
        m_pShaderDeityRayOcclude = new cShader_DeityRayOcclude;
        m_pShaderDeityRay = new cShader_DeityRay;
        m_pShaderDeityRayBlurOcclusion = new cShader_DeityRayBlurOcclusion;
        m_pShaderDeityRayFalloff = new cShader_DeityRayFalloff;
        m_pShaderDeityRayAverage = new cShader_DeityRayAverage;
        m_pShaderDeityRaySampleMips = new cShader_DeityRaySampleMips;
        m_pVertexDecl = CreateRopeVertexDecl(sc_DeityRayVertexElements);
        m_pAngleVertexDecl = CreateRopeVertexDecl(sc_DeityRayAngleVertexElements);

        g_Display.GetDevice()->CreateTexture(1024, 4, 1, 0, D3DFMT_LIN_L16, D3DPOOL_DEFAULT, &m_pACosTexture, 0);
        D3DLOCKED_RECT rect;
        m_pACosTexture->LockRect(0, &rect, 0, 0);
        // An approved exception to R4 (tools/cd2.py LINE_EXCEPTIONS): the rows of a locked texture are Pitch bytes apart,
        // which no typed pointer can step.
        unsigned char *pBits = static_cast<unsigned char *>(rect.pBits);
        unsigned short *pRow0 = reinterpret_cast<unsigned short *>(pBits);
        unsigned short *pRow1 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch);
        unsigned short *pRow2 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch * 2);
        unsigned short *pRow3 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch * 3);
        m_pACosTexture->Format.ExpAdjust = 1;
        for (unsigned int i = 0; i < 1024; ++i)
        {
            float fAngle = acosf(i * (1.0f / 512.0f) - 1.0f) / Pi2;
            // Halved, as the texture's exponent adjust doubles what the shader reads. CD2 keeps the two products apart,
            // which needs the halves in locals.
            float fValue0 = fAngle * 0.5f;
            float fValue1 = (0.5f - fAngle + 0.5f) * 0.5f;
            float fValue2 = (fAngle + 0.25f) * 0.5f;
            float fValue3 = (0.25f - fAngle - 1.0f) * 0.5f;
            pRow0[i] = static_cast<int>(fValue0 * 65535.0f);
            pRow1[i] = static_cast<int>(fValue1 * 65535.0f);
            pRow2[i] = static_cast<int>(fValue2 * 65535.0f);
            pRow3[i] = static_cast<int>(fValue3 * 65535.0f);
        }
        m_pACosTexture->UnlockRect(0);
    }

    void cDeityRay::TermShaders()
    {
        delete m_pShaderDeityRayOcclude;
        delete m_pShaderDeityRay;
        delete m_pShaderDeityRayBlurOcclusion;
        delete m_pShaderDeityRayFalloff;
        delete m_pShaderDeityRayAverage;
        delete m_pShaderDeityRaySampleMips;
        m_pVertexDecl->Release();
        m_pACosTexture->Release();
    }
}
