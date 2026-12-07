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
#include "VFX/cClippedPlanarDecalShader.h"
#include "VFX/cLargePlanarDecalMultiplicativeShader.h"
#include "VFX/cLargePlanarDecalShader.h"
#include "VFX/cHemisphericalDecalMultiplicativeShader.h"
#include "VFX/cHemisphericalDecalShader.h"
#include "VFX/cPlanarDecalMultiplicativeShader.h"
#include "VFX/cPlanarDecalShader.h"
#include "VFX/cSphericalDecalMultiplicativeShader.h"
#include "VFX/cSphericalDecalShader.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "VFX/cProjectedDecal.h"
#include "cd2/memory.h"
#include <stdlib.h>
#include <stdio.h>

namespace VFX
{
    // CD2 0x827A5698. The tile tables are RuffKing's c_NumTiles (CD2 0x820E692C) and g_TilingRects
    // (CD2 0x83096184, 2 rects for tile type 0); s_nDecalTileType is this object's copy at 0x83801168
    // (the name is ours).
    static unsigned int s_nDecalTileType;
    static unsigned int const c_NumTiles[1] = { 2 };
    static _D3DRECT g_TilingRects[1][2] =
    {
        { { 0, 0, 0x500, 0x1E4 }, { 0, 0x1E0, 0x500, 0x2D0 } }
    };

    unsigned int GetMaxDecalTileExtent()
    {
        unsigned int maxExtent = 0;
        for (unsigned int i = 0; i < c_NumTiles[s_nDecalTileType]; ++i)
        {
            unsigned int extent = g_TilingRects[s_nDecalTileType][i].y2 - g_TilingRects[s_nDecalTileType][i].y1;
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

    cSphericalDecalShader *cSphericalDecalShader::ms_pInstance;

    bool cSphericalDecalShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cSphericalDecalShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cSphericalDecalShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cSphericalDecalMultiplicativeShader *cSphericalDecalMultiplicativeShader::ms_pInstance;

    bool cSphericalDecalMultiplicativeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cSphericalDecalMultiplicativeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cSphericalDecalMultiplicativeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cPlanarDecalShader *cPlanarDecalShader::ms_pInstance;

    bool cPlanarDecalShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cPlanarDecalShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cPlanarDecalShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cPlanarDecalMultiplicativeShader *cPlanarDecalMultiplicativeShader::ms_pInstance;

    bool cPlanarDecalMultiplicativeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cPlanarDecalMultiplicativeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cPlanarDecalMultiplicativeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cHemisphericalDecalShader *cHemisphericalDecalShader::ms_pInstance;

    bool cHemisphericalDecalShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cHemisphericalDecalShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cHemisphericalDecalShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cHemisphericalDecalMultiplicativeShader *cHemisphericalDecalMultiplicativeShader::ms_pInstance;

    bool cHemisphericalDecalMultiplicativeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cHemisphericalDecalMultiplicativeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cHemisphericalDecalMultiplicativeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cLargePlanarDecalShader *cLargePlanarDecalShader::ms_pInstance;

    bool cLargePlanarDecalShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cLargePlanarDecalShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cLargePlanarDecalShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cLargePlanarDecalMultiplicativeShader *cLargePlanarDecalMultiplicativeShader::ms_pInstance;

    bool cLargePlanarDecalMultiplicativeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cLargePlanarDecalMultiplicativeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cLargePlanarDecalMultiplicativeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cClippedPlanarDecalShader *cClippedPlanarDecalShader::ms_pInstance;

    bool cClippedPlanarDecalShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cClippedPlanarDecalShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cClippedPlanarDecalShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    // CD2 0x827A5640: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cProjectedDecal::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cProjectedDecal;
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
}
