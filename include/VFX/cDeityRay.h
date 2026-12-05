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
        // CD2's TermShaders (0x827939A0) deletes these through slot 0, then releases
        // the two dynamic textures; the concrete shader types are not yet modelled.
        cShader *m_pShader18;
        cShader *m_pShader1C;
        cShader *m_pShader20;
        cShader *m_pShader24;
        cShader *m_pShader28;
        cShader *m_pShader2C;
        D3DResource *m_pTexture30;
        unsigned char m_unmodelled34[0x3C - 0x34];
        D3DResource *m_pTexture3C;
        unsigned char m_unmodelled40[0x6B0 - 0x40];

        void TermShaders();

        CD2_LAYOUT_CHECKS(cDeityRay,
            CD2_SIZE(cDeityRay, 0x6B0)
            CD2_OFFSET(cDeityRay, m_pShader18, 0x18)
            CD2_OFFSET(cDeityRay, m_pShader2C, 0x2C)
            CD2_OFFSET(cDeityRay, m_pTexture30, 0x30)
            CD2_OFFSET(cDeityRay, m_pTexture3C, 0x3C))

    };
}

#endif
