// src/VFX/cGlobalLightManager.cpp
//
// Class: cGlobalLightManager (namespace: VFX). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cGlobalLightManager.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/cGlobalLightManager.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/cGlobalLightManager.cpp

#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "VFX/cGlobalLightManager.h"
#include "VFX/cGlobalLightManagerShader.h"
#include "VFX/cGlobalLightPool.h"
#include "cd2/memory.h"

namespace VFX
{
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

    cShader::ReloadCallback cGlobalLightManagerShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    Fun_Runtime::cClass &cGlobalLightManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cGlobalLightManagerClass = new Fun_Runtime::cClass(0x1F97F, "cGlobalLightManager", 0x5AE0);
        return *cGlobalLightManagerClass;
    }

    void cGlobalLightManager::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cNonGameBase::HandleAttributes(packet);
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

    void cGlobalLightManager::InitOccludedLight(cGlobalLight **pLight, char)
    {
        if (!AddOccludedLight(*pLight))
        {
            g_GlobalLightPool.Free(*pLight);
            *pLight = 0;
        }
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
