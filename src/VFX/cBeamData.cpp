// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "VFX/cBeamShaders.h"
#include "rws/classfactory.h"
#include "VFX/cBeamData.h"
#include "VFX/cBeamManager.h"
#include "VFX/VFXTexture.h"
#include "Renderer/Display.h"
#include "cd2/memory.h"

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    RWS::CAttributeHandler *cBeamData::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cBeamData;
    }

    cBeamData::~cBeamData()
    {
    }

    const char *cBeamData::RetClassName() const
    {
        return "cBeamData";
    }

    // CD2 keeps the manager's registered-class getter in this object's range (table 0x82155350, slot 0).
    const Fun_Runtime::cClass &cBeamManager::RetClass() const
    {
        return *ms_pcBeamManagerClass;
    }

    bool cBeamManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcBeamManagerClass->IsA(c);
    }

    cBeamManager *g_pBeamManager;

    cBeamManager::cBeamManager()
        : m_nTotalNumPulses(0)
    {
        D3DDevice *pDevice = g_Display.GetDevice();
        m_pBeamShader = new cShader_Beam;
        InitVertexDecl();
        LoadVFXTexture(pDevice, "d:\\Textures\\Cylinder_Grad.dds", &m_pBeamTexture);
        LoadVFXTexture(pDevice, "d:\\Textures\\Spots.dds", &m_pSpotTexture);
        LoadVFXTexture(pDevice, "d:\\Textures\\Flash_01.dds", &m_pPulseTexture);
        g_pBeamManager = this;
        m_vBeams.reserve(64);
        m_vActiveBeams.reserve(64);
    }

    void cBeamManager::InitVertexDecl()
    {
        D3DVERTEXELEMENT9 elements[5] =
        {
            { 0, 0x00, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
            { 0, 0x0C, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
            { 0, 0x10, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1 },
            { 0, 0x14, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
            D3DDECL_END()
        };
        m_pVertexDecl = CreateRopeVertexDecl(elements);
    }

    static RWS::CClassFactory::CRegistrar cBeamDataRegistrar(
        "cBeamData", cBeamData::MakeNew, 0x88, false);

}
