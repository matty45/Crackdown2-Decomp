#ifndef VFX_cDepthOfField_H
#define VFX_cDepthOfField_H

#include <xtl.h>
#include "cd2/layout.h"
#include "Cmd/cConsoleCommand.h"
#include "rws/attributes.h"

namespace VFX
{
    class cShader;

    class cDepthOfField : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual void HandleAttributes(const RWS::CAttributePacket &);   // CD2 0x82795A80 (not written yet)
        virtual const char *RetClassName() const;
    public:
        // Out of line: CD2 0x827958B0 (MakeNew calls it).
        cDepthOfField();

    private:
        // Expanded in the constructor.
        void InitShaders();
        // CD2 0x82796370.
        static void ToggleDOF(void *pObjectUntyped, wchar_t *sArgs);

        cShader *m_pShaderDOFCalcBlur;          // 0x18
        cShader *m_pShaderDOF;                  // 0x1C
        D3DVertexDeclaration *m_pVertexDecl;    // 0x20 (ours; RuffKing has none)
        D3DTexture m_ScreenBuffer;              // 0x24
        void *m_pTextureMemory;                 // 0x58
        bool m_Enabled;                         // 0x5C
        float m_NearDistance;                   // 0x60
        float m_FarDistance;                    // 0x64
        float m_BlurRadius;                     // 0x68
        Cmd::cConsoleCommand m_DOFToggleCmd;    // 0x6C
        static cDepthOfField *ms_pInstance;     // CD2 0x83801110

        CD2_LAYOUT_CHECKS(cDepthOfField, CD2_SIZE(cDepthOfField, 0x8C)
            CD2_OFFSET(cDepthOfField, m_ScreenBuffer, 0x24)
            CD2_OFFSET(cDepthOfField, m_pTextureMemory, 0x58)
            CD2_OFFSET(cDepthOfField, m_DOFToggleCmd, 0x6C))

    };
}

#endif
