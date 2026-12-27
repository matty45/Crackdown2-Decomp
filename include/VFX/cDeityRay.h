#ifndef VFX_cDeityRay_H
#define VFX_cDeityRay_H

#include <xtl.h>
#include "cd2/layout.h"
#include "rws/attributes.h"

namespace VFX
{
    class cShader;

    class cDeityRay : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
    public:
        // Out of line: CD2 0x82792528 (MakeNew calls it).
        cDeityRay();

    private:
        cShader *m_pShaderDeityRayOcclude;          // 0x18
        cShader *m_pShaderDeityRay;                 // 0x1C
        cShader *m_pShaderDeityRayBlurOcclusion;    // 0x20
        cShader *m_pShaderDeityRayFalloff;          // 0x24
        cShader *m_pShaderDeityRayAverage;          // 0x28
        cShader *m_pShaderDeityRaySampleMips;       // 0x2C
        // The two declarations are not in RuffKing's class; the names are ours. TermShaders releases only the first.
        D3DVertexDeclaration *m_pVertexDecl;        // 0x30
        D3DVertexDeclaration *m_pAngleVertexDecl;   // 0x34
        void *m_pTextureMemory;                     // 0x38
        D3DTexture *m_pACosTexture;                 // 0x3C
        unsigned char m_unmodelled40[0x6B0 - 0x40];

        // CD2 0x82793710 (the constructor calls it).
        void InitShaders();
        // CD2 0x827939A0.
        void TermShaders();

        CD2_LAYOUT_CHECKS(cDeityRay,
            CD2_SIZE(cDeityRay, 0x6B0)
            CD2_OFFSET(cDeityRay, m_pShaderDeityRayOcclude, 0x18)
            CD2_OFFSET(cDeityRay, m_pShaderDeityRaySampleMips, 0x2C)
            CD2_OFFSET(cDeityRay, m_pVertexDecl, 0x30)
            CD2_OFFSET(cDeityRay, m_pACosTexture, 0x3C))

    };
}

#endif
