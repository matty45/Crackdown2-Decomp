// src/VFX/cSkidMarks.cpp
//
// Class: cSkidMarks (namespace: VFX). The address range and the evidence for it are in config/splits.txt; RuffKing's
// object for it is cSkidMarks.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/cSkidMarks.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/cSkidMarks.cpp

#include "VFX/cSkidMarksShaders.h"
#include "rws/classfactory.h"
#include "VFX/cSkidMarks.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "Renderer/Display.h"
#include "VFX/VFXTexture.h"
#include <stdio.h>

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    const Fun_Runtime::cClass &cSkidMarks::RetClass() const
    {
        return *ms_pcSkidMarksClass;
    }

    bool cSkidMarks::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcSkidMarksClass->IsA(c);
    }

    const char *cSkidMarks::RetClassName() const
    {
        return "cSkidMarks";
    }

    Fun_Runtime::cClass &cSkidMarks::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cSkidMarksClass = new Fun_Runtime::cClass(0x1EE7C0DF, "cSkidMarks", 0x2CC);
        return *cSkidMarksClass;
    }

    const Fun_Runtime::cClass *cSkidMarks::ms_pcSkidMarksClass = &cSkidMarks::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cSkidMarkscNonGameBaseInheritRegistrar(
        cSkidMarks::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cSkidMarksRegistrar(
        "cSkidMarks", cSkidMarks::MakeNew, 0x2cc, false);

    D3DTexture *cSkidMarks::ms_pTextures[msc_MaxSkidMarkTextures];
    unsigned int cSkidMarks::ms_NumTextures;
    cSkidMarks *g_pSkidMarks;
    cSkidMarks::cTextureMap cSkidMarks::ms_TextureMap;

    // CD2 0x827B7A90: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cSkidMarks::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cSkidMarks;
    }

    // CD2 0x827B8150.
    unsigned int cSkidMarks::GetTextureID(const char *name)
    {
        if (ms_NumTextures == msc_MaxSkidMarkTextures)
            return 0xFFFFFFFF;
        cTextureMap::iterator it = ms_TextureMap.find(name);
        if (it == ms_TextureMap.end())
        {
            char szFileName[MAX_PATH];
            sprintf_s(szFileName, "d:\\Textures\\%s.dds", name);
            D3DTexture *pTexture = 0;
            if (FAILED(LoadVFXTexture(g_Display.GetDevice(), szFileName, &pTexture)))
                return 0xFFFFFFFF;
            it = ms_TextureMap.insert(std::make_pair(name, ms_NumTextures)).first;
            ms_pTextures[ms_NumTextures] = pTexture;
            if (g_pSkidMarks && g_pSkidMarks->m_pVertices)
                g_pSkidMarks->InitTextureBuffer(ms_NumTextures);
            ++ms_NumTextures;
        }
        if (it != ms_TextureMap.end())
            return it->second;
        return 0xFFFFFFFF;
    }

    // CD2 0x827B8288.
    void cSkidMarks::InitShaders()
    {
        m_pShader = new cShader_SkidMarks;
        D3DVERTEXELEMENT9 elements[5] =
        {
            { 0, 0x00, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
            { 0, 0x0C, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
            { 0, 0x14, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
            { 0, 0x18, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2 },
            D3DDECL_END()
        };
        m_pVertexDecl = CreateRopeVertexDecl(elements);
        GetTextureID("SFXVH025_Tyre_Skidmarks");
    }
}
