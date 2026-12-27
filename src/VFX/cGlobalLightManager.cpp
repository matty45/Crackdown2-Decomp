// src/VFX/cGlobalLightManager.cpp
//
// Class: cGlobalLightManager (namespace: VFX). The address range and the evidence for it are in config/splits.txt;
// RuffKing's object for it is cGlobalLightManager.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/cGlobalLightManager.h.
//
// The open functions:
//     py -I tools/cd2.py tasks src/VFX/cGlobalLightManager.cpp

#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "VFX/cGlobalLightManager.h"
#include "VFX/cGlobalLightShaders.h"
#include "VFX/cGlobalLightPool.h"
#include "VFX/cAfterlightRounded.h"
#include "VFX/cAfterlightSearchlight.h"
#include "VFX/cAfterlightSpherical.h"
#include "VFX/cLightData.h"
#include "VFX/VFXTexture.h"
#include "Renderer/Display.h"
#include "cd2/memory.h"

namespace VFX
{
    cGlobalLightManager::cLightDataMap cGlobalLightManager::m_LightDataMap;
    Fun_Runtime::cVector<cLightData *> cGlobalLightManager::m_vLightData;
    Fun_Runtime::cRandGen cGlobalLightManager::ms_RandGen;

    // CD2 0x827FB3F8: stores the alpha and forwards both afterlight colours scaled by it.
    void cGlobalLight::SetAlphaPercent(float fAlpha)
    {
        m_fAlphaPercent = fAlpha;
        if (m_pAfterLightBase)
        {
            const cLightData *pData = cGlobalLightManager::m_vLightData[m_nType];
            Fun_Runtime::RGBAReal diffuse = pData->m_DiffuseColor;
            Fun_Runtime::RGBAReal inscatter = pData->m_InscatterColor;
            inscatter.red *= fAlpha;
            inscatter.green *= fAlpha;
            inscatter.blue *= fAlpha;
            inscatter.alpha = 1.0f;
            diffuse.red *= fAlpha;
            diffuse.green *= fAlpha;
            diffuse.blue *= fAlpha;
            diffuse.alpha = 1.0f;
            m_pAfterLightBase->SetColour(diffuse, inscatter);
        }
    }

    void cGlobalLight::SetOccluded(bool bOccluded)
    {
        if (bOccluded)
        {
            if (!IsOccluded())
                cGlobalLightManager::ms_pSingleton->AddOccludedLight(this);
        }
        else if (IsOccluded())
            cGlobalLightManager::ms_pSingleton->RemoveOccludedLight(this);
    }

    // CD2 0x827FB598: switches the light on/off and reinitializes its afterlight state.
    void cGlobalLight::SetMode(unsigned char nMode)
    {
        switch (nMode)
        {
        case 1:
            m_nFlags |= eLP_On;
            {
                const cLightData *pData = cGlobalLightManager::m_vLightData[m_nType];
                if (pData->m_bPulse)
                    m_fPulseScale = (float)cGlobalLightManager::ms_RandGen.Rand() * 0.000030518509f;
                InitAfterLight(&m_pAfterLightBase, pData, this);
            }
            break;
        case 0:
            m_nFlags &= ~eLP_On;
            cGlobalLightManager::ms_pSingleton->TermAfterLight(
                &m_pAfterLightBase, cGlobalLightManager::m_vLightData[m_nType]);
            break;
        }
    }

    // CD2 0x827FB6B0: releases the old afterlight and builds the new type's one when the type changes.
    void cGlobalLight::SetType_ReInit(char nType)
    {
        if (m_nType == nType)
            return;
        cGlobalLightManager *pManager = cGlobalLightManager::ms_pSingleton;
        pManager->TermAfterLight(&m_pAfterLightBase, cGlobalLightManager::m_vLightData[m_nType]);
        m_nType = nType;
        InitAfterLight(&m_pAfterLightBase, cGlobalLightManager::m_vLightData[m_nType], this);
    }

    void cGlobalLight::SetColour(unsigned char r, unsigned char g, unsigned char b)
    {
        Fun_Runtime::RGBAReal colour = {
            (float)r * (1.0f / 255.0f), (float)g * (1.0f / 255.0f), (float)b * (1.0f / 255.0f), 1.0f };
        m_Colour = 0xFF000000 | (r << 16) | (g << 8) | b;
        if (m_pAfterLightBase)
            m_pAfterLightBase->SetColour(colour, colour);
    }

    void cGlobalLight::FadeIn(float fFadeDuration)
    {
        if (IsFadingOut())
        {
            m_nFlags &= ~eLP_FadeOut;
            m_nCurrentFadeTime = (unsigned short)((1.0f - (float)m_nCurrentFadeTime / (float)m_nFadeDuration) *
                fFadeDuration * 1000.0f);
        }
        else
        {
            m_nCurrentFadeTime = 0;
            SetMode(0);
        }

        m_nFadeDuration = (unsigned short)(fFadeDuration * 1000.0f);
        m_nFlags |= eLP_FadeIn;
    }

    const char *cGlobalLightManager::RetClassName() const
    {
        return "cGlobalLightManager";
    }

    Fun_Runtime::cClass &cGlobalLightManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cGlobalLightManagerClass = new Fun_Runtime::cClass(0x1F97F, "cGlobalLightManager", 0x5AE0);
        return *cGlobalLightManagerClass;
    }

    D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

    cGlobalLightManager *g_pGlobalLightManager;

    cGlobalLightManager::cGlobalLightManager()
        : m_bNightTime(false), m_nToDTransitionTime(0)
    {
        ms_pSingleton = this;
        g_pGlobalLightManager = this;
        InitializeCriticalSection(&m_blEntry);
        D3DDevice *pDevice = g_Display.GetDevice();
        m_pShader = new cShader_GlobalLights;
        InitializeOcclusionVertexDecl();
        LoadVFXTexture(pDevice, "d:\\Textures\\Lights.dds", &m_pTexture);
        AcquireDevice();
        for (int i = 0; i < 512; ++i)
        {
            m_aOcclusionData[i].m_bIssued = false;
            m_aOcclusionData[i].m_bUsed = false;
            m_aOcclusionData[i].m_bReady = false;
            m_aOcclusionData[i].m_fFractionVisible = 0.0f;
            pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_aOcclusionData[i].m_pQuery);
        }
        ReleaseDevice();
    }

    // CD2 0x827FBC88: builds the five-entry occlusion vertex declaration (name ours).
    void cGlobalLightManager::InitializeOcclusionVertexDecl()
    {
        D3DVERTEXELEMENT9 elements[5] =
        {
            { 0, 0, 0x2A23B9, 0, 0, 0 },
            { 0, 12, 0x182886, 0, 10, 0 },
            { 0, 16, 0x182886, 0, 10, 1 },
            { 0, 20, 0x2C23A5, 0, 5, 0 },
            D3DDECL_END()
        };
        m_pOcclusionVertexDecl = CreateRopeVertexDecl(elements);
    }

    void cGlobalLightManager::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cNonGameBase::HandleAttributes(packet);
    }
}

namespace Equip
{
    // CD2 0x827FBF30: returns the light-type index registered under name, or -1 when the name is unknown.
    // Plain EXACT; the per-file LTCG model expands std::_Tree::find into this function, where CD2 calls its
    // out-of-line copy (0x827FFB40), so it is not exact under check --ltcg.
    char LookupLightID(const char *name)
    {
        VFX::cGlobalLightManager::cLightDataMap::const_iterator it =
            VFX::cGlobalLightManager::m_LightDataMap.find(name);
        if (it != VFX::cGlobalLightManager::m_LightDataMap.end())
            return it->second;
        return -1;
    }
}

namespace VFX
{
    void cGlobalLightManager::TermAfterLight(cAfterlightBase **ppAfterLight, const cLightData *pData)
    {
        if (*ppAfterLight)
        {
            RtlEnterCriticalSection(&m_blEntry);
            switch (pData->m_Mode)
            {
            case 1:
                FreeALRounded(reinterpret_cast<cAfterlightRounded **>(ppAfterLight));
                break;
            case 2:
                FreeALSpherical(reinterpret_cast<cAfterlightSpherical **>(ppAfterLight));
                break;
            case 3:
                FreeALSearchlight(reinterpret_cast<cAfterlightSearchlight **>(ppAfterLight));
                break;
            }
            *ppAfterLight = 0;
            RtlLeaveCriticalSection(&m_blEntry);
        }
    }

    bool cGlobalLightManager::AddOccludedLight(cGlobalLight *pLight)
    {
        short nIndex = GetOccludedLightIndex();
        if (nIndex == -1)
            return false;

        RtlEnterCriticalSection(&m_blEntry);
        pLight->m_nOcclusionIndex = nIndex;
        m_vOccludedLights.push_back(pLight);
        RtlLeaveCriticalSection(&m_blEntry);
        return true;
    }

    // CD2 0x827FC3B0 keeps the result in a register of its own, which it sets before it leaves the critical section.
    bool cGlobalLightManager::RemoveOccludedLight(cGlobalLight *pLightToRemove)
    {
        bool bRemoved = false;
        cGlobalLight **const last = m_vOccludedLights.end();
        for (cGlobalLight **it = m_vOccludedLights.begin(); it != last; ++it)
        {
            cGlobalLight *pLight = *it;
            if (pLight == pLightToRemove)
            {
                RtlEnterCriticalSection(&m_blEntry);
                m_vOccludedLights.erase(it);
                ReturnOccludedLightIndex(pLight->m_nOcclusionIndex);
                pLight->m_nOcclusionIndex = -1;
                bRemoved = true;
                RtlLeaveCriticalSection(&m_blEntry);
                break;
            }
        }
        return bRemoved;
    }

    void cGlobalLightManager::GetLight(cGlobalLight **pLight, char nType)
    {
        cGlobalLight *pNewLight = cGlobalLightPool::GetOne();
        *pLight = pNewLight;
        if (pNewLight)
        {
            pNewLight->Reset();
            (*pLight)->SetType(nType);
        }
    }

    void cGlobalLightManager::InitOccludedLight(cGlobalLight **pLight, char nType)
    {
        GetLight(pLight, nType);
        if (*pLight)
            ms_pSingleton->AddOccludedLightOrFree(pLight);
    }

    void cGlobalLightManager::AddOccludedLightOrFree(cGlobalLight **pLight)
    {
        if (!AddOccludedLight(*pLight))
        {
            g_GlobalLightPool.Free(*pLight);
            *pLight = 0;
        }
    }

    // CD2 0x827FC5C0: builds the light's afterlight and appends it to the manager's list.
    bool cGlobalLight::Init()
    {
        const cLightData *pData = cGlobalLightManager::m_vLightData[m_nType];
        cGlobalLightManager *pManager = cGlobalLightManager::ms_pSingleton;
        InitAfterLight(&m_pAfterLightBase, pData, this);
        pManager->m_vLights.push_back(this);
        return true;
    }

    // CD2 0x827FC500: frees the light's occlusion slot, releases its afterlight and returns it to the pool.
    void cGlobalLightManager::ReturnLight(cGlobalLight **pLight)
    {
        cGlobalLightManager *pManager = ms_pSingleton;
        if (*pLight)
        {
            if ((*pLight)->IsOccluded())
                pManager->RemoveOccludedLight(*pLight);
            pManager->TermAfterLight(&(*pLight)->m_pAfterLightBase, m_vLightData[(*pLight)->m_nType]);
            g_GlobalLightPool.Free(*pLight);
            *pLight = 0;
        }
    }

    bool RemoveGlobalLight(cGlobalLight *pLight)
    {
        cGlobalLightManager *pManager = cGlobalLightManager::ms_pSingleton;
        cGlobalLight **end = pManager->m_vLights.end();
        for (cGlobalLight **it = pManager->m_vLights.begin(); it != end; ++it)
        {
            cGlobalLight *pCandidate = *it;
            if (pCandidate == pLight)
            {
                pManager->TermAfterLight(&pCandidate->m_pAfterLightBase, pManager->RetLightData(pCandidate->m_nType));
                RtlEnterCriticalSection(&pManager->m_blEntry);
                pManager->m_vLights.erase(it);
                RtlLeaveCriticalSection(&pManager->m_blEntry);
                return true;
            }
        }
        return false;
    }

    // CD2 0x827FC730: release every light's after-light, reset the occlusion records and empty both light vectors.
    void cGlobalLightManager::RemoveAllLights()
    {
        for (cGlobalLight **it = m_vLights.begin(); it != m_vLights.end(); ++it)
            TermAfterLight(&(*it)->m_pAfterLightBase, RetLightData((*it)->m_nType));

        for (int i = 0; i < 512; ++i)
        {
            m_aOcclusionData[i].m_bUsed = false;
            m_aOcclusionData[i].m_bIssued = false;
            m_aOcclusionData[i].m_bReady = false;
            m_aOcclusionData[i].m_fFractionVisible = 0.0f;
        }

        RtlEnterCriticalSection(&m_blEntry);
        m_vLights.clear();
        m_vOccludedLights.clear();
        RtlLeaveCriticalSection(&m_blEntry);
    }

    const Fun_Runtime::cClass *cGlobalLightManager::ms_pcGlobalLightManagerClass = &cGlobalLightManager::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cGlobalLightManagerRegistrar(
        "cGlobalLightManager", cGlobalLightManager::MakeNew, 0x5AE0, false);

    // CD2 0x8300B498: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cGlobalLightManagercNonGameBaseInheritRegistrar(
        VFX::cGlobalLightManager::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x827FAFE0: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cGlobalLightManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cGlobalLightManager;
    }
}
