#include "VFX/cDepthOfFieldShaders.h"
#include "rws/classfactory.h"
#include "VFX/cDepthOfField.h"
#include "cd2/memory.h"

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    static const D3DVERTEXELEMENT9 sc_DOFVertexElements[] =
    {
        { 0, 0x00, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 0x10, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };

    cDepthOfField *cDepthOfField::ms_pInstance;

    const char *cDepthOfField::RetClassName() const
    {
        return "cDepthOfField";
    }

    static RWS::CClassFactory::CRegistrar cDepthOfFieldRegistrar(
        "cDepthOfField", cDepthOfField::MakeNew, 0x8c, false);

    // CD2 0x82795510: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cDepthOfField::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cDepthOfField;
    }

    cDepthOfField::cDepthOfField()
        : m_pTextureMemory(0), m_Enabled(true), m_NearDistance(50.0f), m_FarDistance(1000.0f), m_BlurRadius(10.0f)
    {
        ms_pInstance = this;
        InitShaders();
        m_DOFToggleCmd.Add(L"toggle_dof", ToggleDOF, this, L"Toggle DOF effect", L"vfx", false, 0);
    }

    inline void cDepthOfField::InitShaders()
    {
        m_pShaderDOFCalcBlur = new cShader_DOFCalcBlur;
        m_pShaderDOF = new cShader_DOF;
        m_pVertexDecl = CreateRopeVertexDecl(sc_DOFVertexElements);
    }

    void cDepthOfField::ToggleDOF(void *pObjectUntyped, wchar_t *)
    {
        cDepthOfField *pObject = static_cast<cDepthOfField *>(pObjectUntyped);
        pObject->m_Enabled = !pObject->m_Enabled;
    }
}
