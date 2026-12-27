// src/VFX/cProjectedDecal.cpp
//
// Class: cProjectedDecal (namespace: VFX). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cProjectedDecal.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/cProjectedDecal.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/cProjectedDecal.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "VFX/cProjectedDecalShaders.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "Renderer/Tiling.h"
#include "VFX/cProjectedDecal.h"
#include "PHYSICS/cDynamicBody.h"
#include "VFX/SphericalDecalVertex.h"
#include "VFX/VFXTexture.h"
#include "Renderer/Display.h"
#include "rws/logic.h"
#include "rws/msg.h"
#include "rws/time.h"
#include "cd2/memory.h"
#include <stdlib.h>
#include <stdio.h>

namespace VFX
{
    // CD2 0x827A5698: RuffKing's GetTileHeight, a static function of the tiling header; this is the object's copy.
    unsigned int GetMaxDecalTileExtent()
    {
        unsigned int maxExtent = 0;
        for (unsigned int i = 0; i < c_NumTiles[g_TilingMode]; ++i)
        {
            unsigned int extent = g_TilingRects[g_TilingMode][i].y2 - g_TilingRects[g_TilingMode][i].y1;
            if (maxExtent <= extent)
                maxExtent = extent;
        }
        return maxExtent;
    }

    const Fun_Runtime::cClass &cProjectedDecal::RetClass() const
    {
        return *ms_pcProjectedDecalClass;
    }

    bool cProjectedDecal::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcProjectedDecalClass->IsA(c);
    }

    const char *cProjectedDecal::RetClassName() const
    {
        return "cProjectedDecal";
    }

    Fun_Runtime::cClass &cProjectedDecal::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cProjectedDecalClass = new Fun_Runtime::cClass(0x1EE7F00D, "cProjectedDecal", 0x28C);
        return *cProjectedDecalClass;
    }

    const Fun_Runtime::cClass *cProjectedDecal::ms_pcProjectedDecalClass = &cProjectedDecal::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cProjectedDecalRegistrar(
        "cProjectedDecal", cProjectedDecal::MakeNew, 0x28C, false);

    // CD2 0x83007BF8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cProjectedDecalcNonGameBaseInheritRegistrar(
        VFX::cProjectedDecal::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    cProjectedDecal *g_pProjectedDecal;

    cProjectedDecal::cTextureMap cProjectedDecal::ms_TextureMap;
    // CD2 0x83007D20: starts with 32 null textures.
    Fun_Runtime::cVector<D3DTexture *> cProjectedDecal::ms_Textures(32);

    // CD2 0x827A5640: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cProjectedDecal::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cProjectedDecal;
    }

    // CD2 0x827A6678.
    cProjectedDecal::cProjectedDecal()
        : m_MaxDecals(0), m_DecalBufferSize(0), m_FadeNear(100.0f), m_FadeFar(200.0f), m_FadeTime(60.0f),
          m_Time(0.0f), m_FalloffPower(1.0f), m_NumSphericalDecals(0), m_DecalBuffer(1), m_DecalRenderBuffer(0),
          m_NextDecalID(0), m_DecalHeadID(0), m_Paused(false), m_DidUpdate(false)
    {
        g_pProjectedDecal = this;
        LinkMsg(RWS::iMsgRunningPostTick, 0, 0);
        m_TestDecalCmd.Add(L"testdecal", TestDecal, this, L"Test spherical decal", L"vfx", false, 0);
        m_TestPlanarDecalCmd.Add(L"testplanardecal", TestPlanarDecal, this, L"Test planar decal", L"vfx", false, 0);
        m_TestHemiDecalCmd.Add(L"testhemidecal", TestHemiDecal, this, L"Test hemispherical decal", L"vfx", false, 0);
        m_RebuildDecalCmd.Add(L"rebuilddecal", RebuildDecal, this, L"Rebuild decal shader", L"vfx", false, 0);
        m_DecalFalloffCmd.Add(L"decalfalloff", SetDecalFalloff, this, L"Set decal falloff exponent", L"vfx", false, 0);
        m_DecalRangeCmd.Add(L"decalrange", SetDecalRange, this, L"Set decal fade range", L"vfx", false, 0);
        m_DecalFadeCmd.Add(L"decalfade", SetDecalFade, this, L"Set decal fade time", L"vfx", false, 0);
        m_PauseCmd.Add(L"pausedecal", Pause, this, L"Pause decal system", L"vfx", false, 0);
        InitShaders();
    }

    // CD2 0x827A6A98. RuffKing's TermShaders and TermBuffers have no copies in CD2; their work is here.
    cProjectedDecal::~cProjectedDecal()
    {
        g_pProjectedDecal = 0;
        UnLinkMsg(RWS::iMsgRunningPostTick);

        for (unsigned int i = 0; i < 8; ++i)
            delete m_pSphericalDecalShader[i];
        delete m_pClippedPlanarDecalShader;
        if (m_pSphericalDecalVertexDecl)
            m_pSphericalDecalVertexDecl->Release();
        if (m_pClippedSphericalDecalVertexDecl)
            m_pClippedSphericalDecalVertexDecl->Release();

        // The vertex block (whose start is the first buffer's vertices) and the per-decal arrays are heap blocks.
        XDestroyHeapBlock(m_pSphericalDecalVertices[0]);
        XDestroyHeapBlock(m_pDecalType);
        XDestroyHeapBlock(m_pDecalBody);
        XDestroyHeapBlock(m_pDecalMatrix);
    }

    D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

    // CD2 0x827A6C08. Slots 6 and 7 first share the planar shaders, then get the large planar ones; CD2 builds both
    // declarations' elements on the stack (RuffKing keeps them as static tables), both in one slot: each array has
    // its own scope.
    void cProjectedDecal::InitShaders()
    {
        m_pSphericalDecalShader[0] = new cShader_SphericalDecal;
        m_pSphericalDecalShader[1] = new cShader_SphericalDecalMultiply;
        m_pSphericalDecalShader[2] = new cShader_PlanarDecal;
        m_pSphericalDecalShader[3] = new cShader_PlanarDecalMultiply;
        m_pSphericalDecalShader[4] = new cShader_HemisphericalDecal;
        m_pSphericalDecalShader[5] = new cShader_HemisphericalDecalMultiply;
        m_pSphericalDecalShader[6] = m_pSphericalDecalShader[2];
        m_pSphericalDecalShader[7] = m_pSphericalDecalShader[3];

        {
            D3DVERTEXELEMENT9 sphericalElements[7] =
            {
                { 0, 0x00, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 0x10, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
                { 0, 0x20, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2 },
                { 0, 0x24, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 3 },
                { 0, 0x28, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 4 },
                { 0, 0x2C, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 5 },
                D3DDECL_END()
            };
            m_pSphericalDecalVertexDecl = CreateRopeVertexDecl(sphericalElements);
        }

        m_pClippedPlanarDecalShader = new cShader_ClippedPlanarDecal;
        m_pSphericalDecalShader[6] = new cShader_LargePlanarDecal;
        m_pSphericalDecalShader[7] = new cShader_LargePlanarDecalMultiply;

        {
            D3DVERTEXELEMENT9 clippedElements[8] =
            {
                { 0, 0x00, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 0x10, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 0x20, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
                { 0, 0x30, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2 },
                { 0, 0x34, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 3 },
                { 0, 0x38, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 4 },
                { 0, 0x3C, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 5 },
                D3DDECL_END()
            };
            m_pClippedSphericalDecalVertexDecl = CreateRopeVertexDecl(clippedElements);
        }
    }

    // CD2 0x827A7280: virtual slot 1 of the table at 0x820099E0.
    void cProjectedDecal::HandleAttributes(const RWS::CAttributePacket &attributes)
    {
        cNonGameBase::HandleAttributes(attributes);

        for (RWS::CAttributeCommandIterator it(attributes, "cProjectedDecal"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_MaxDecals:
                m_MaxDecals = rwSwap32(it->GetAs_UInt32());
                InitBuffers();
                break;
            case CMD_DecalFadeNear:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_FadeNear = mem; }
                break;
            case CMD_DecalFadeFar:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_FadeFar = mem; }
                break;
            case CMD_DecalFadeTime:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_FadeTime = mem; }
                break;
            case CMD_FalloffPower:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_FalloffPower = mem; }
                break;
            }
        }
    }

    // CD2 0x827A7498: retires the decals older than the fade time from the head of the ring, then updates the
    // attached ones.
    void cProjectedDecal::HandleEvents(RWS::CMsg &message)
    {
        if (message.Id == RWS::iMsgRunningPostTick)
            Update(RWS::Time::RetDeltaTimeSecs());
    }

    void cProjectedDecal::Update(float fDeltaTime)
    {
        if (m_Paused)
            return;

        m_Time += fDeltaTime;
        SphericalDecalVertex *pVertices = m_pSphericalDecalVertices[m_DecalBuffer];
        while (m_NumSphericalDecals)
        {
            if (m_Time - pVertices[m_SphericalDecalHead].Time < m_FadeTime)
                break;
            if (m_pDecalBody[m_SphericalDecalHead])
                m_pDecalBody[m_SphericalDecalHead]->RemoveDecal();
            m_SphericalDecalHead = (m_SphericalDecalHead + 1) % m_DecalBufferSize;
            ++m_DecalHeadID;
            --m_NumSphericalDecals;
        }

        if (m_SphericalDecalTail < m_SphericalDecalHead)
        {
            UpdateAttachedDecals(m_SphericalDecalHead, m_DecalBufferSize);
            UpdateAttachedDecals(0, m_SphericalDecalTail);
        }
        else
            UpdateAttachedDecals(m_SphericalDecalHead, m_SphericalDecalTail);
        m_DidUpdate = true;
    }

    // CD2 0x821E8528: console command "rebuilddecal" (registered by the constructor). One statement per shader, as in
    // InitShaders: a loop stays a loop in CD2's compiler.
    void cProjectedDecal::RebuildDecal(void *pObjectUntyped, wchar_t *)
    {
        cProjectedDecal *pObject = static_cast<cProjectedDecal *>(pObjectUntyped);
        pObject->m_pSphericalDecalShader[0]->Reload(true);
        pObject->m_pSphericalDecalShader[1]->Reload(true);
        pObject->m_pSphericalDecalShader[2]->Reload(true);
        pObject->m_pSphericalDecalShader[3]->Reload(true);
        pObject->m_pSphericalDecalShader[4]->Reload(true);
        pObject->m_pSphericalDecalShader[5]->Reload(true);
        pObject->m_pSphericalDecalShader[6]->Reload(true);
        pObject->m_pSphericalDecalShader[7]->Reload(true);
    }

    // CD2 0x827A9418: console command "decalfalloff" (registered by the constructor).
    void cProjectedDecal::SetDecalFalloff(void *pObjectUntyped, wchar_t *sArgs)
    {
        cProjectedDecal *pObject = static_cast<cProjectedDecal *>(pObjectUntyped);
        pObject->m_FalloffPower = static_cast<float>(_wtof(sArgs));
    }

    // CD2 0x827A9450: console command "decalrange" (registered by the constructor).
    void cProjectedDecal::SetDecalRange(void *pObjectUntyped, wchar_t *sArgs)
    {
        cProjectedDecal *pObject = static_cast<cProjectedDecal *>(pObjectUntyped);
        char buffer[0x100];
        wcstombs(buffer, sArgs, 0x100);
        sscanf(buffer, "%f %f", &pObject->m_FadeNear, &pObject->m_FadeFar);
    }

    // CD2 0x827A94A0: console command "decalfade" (registered by the constructor).
    void cProjectedDecal::SetDecalFade(void *pObjectUntyped, wchar_t *sArgs)
    {
        cProjectedDecal *pObject = static_cast<cProjectedDecal *>(pObjectUntyped);
        pObject->m_FadeTime = static_cast<float>(_wtof(sArgs));
    }

    // CD2 0x827A94D8: console command "pausedecal" (registered by the constructor).
    void cProjectedDecal::Pause(void *pObjectUntyped, wchar_t *sArgs)
    {
        cProjectedDecal *pObject = static_cast<cProjectedDecal *>(pObjectUntyped);
        pObject->m_Paused = _wtoi(sArgs) != 0;
    }

    unsigned int cProjectedDecal::GetTextureID(const char *name)
    {
        if (*name == 0)
            return 0xFFFFFFFF;
        cTextureMap::iterator it = ms_TextureMap.find(name);
        if (it == ms_TextureMap.end())
        {
            char szFileName[MAX_PATH];
            sprintf_s(szFileName, "d:\\Textures\\%s.dds", name);
            D3DTexture *pTexture = 0;
            if (FAILED(LoadVFXTexture(g_Display.GetDevice(), szFileName, &pTexture)))
                return 0xFFFFFFFF;
            it = ms_TextureMap.insert(std::make_pair(name, ms_Textures.size())).first;
            ms_Textures.push_back(pTexture);
        }
        if (it != ms_TextureMap.end())
            return it->second;
        return 0xFFFFFFFF;
    }
}
