// src/VFX/cPostProcessEffectsControl.cpp: RuffKing's Libraries/Shared/VFX/cPostProcessEffects.cpp: the post-process
// effect list (cPostProcessEffects, its implementation and singleton) and the control object that keeps it alive.

#include "rws/classfactory.h"
#include "VFX/cPostProcessEffectsControl.h"
#include "VFX/cPostProcessEffectsImpl.h"
#include "VFX/cPostProcessEffect.h"

// RuffKing's name; CD2 0x83801180.
static VFX::cPostProcessEffects *g_sPostProcessEffects;

namespace VFX
{
    RWS::CAttributeHandler *cPostProcessEffectsControl::MakeNew(const RWS::CAttributePacket &attr, bool)
    {
        return new cPostProcessEffectsControl(attr);
    }

    const char *cPostProcessEffectsControl::RetClassName() const
    {
        return "cPostProcessEffectsControl";
    }
}

// CD2 0x827A4F58: adds an effect once.
int cPostProcessEffectsImpl::AddEffect(VFX::cPostProcessEffect *pEffect)
{
    RtlEnterCriticalSection(&m_CriticalSection);
    for (unsigned long i = 0; i < GetNumEffects(); i++)
    {
        if (m_arrEffects[i] == pEffect)
        {
            RtlLeaveCriticalSection(&m_CriticalSection);
            return 0;
        }
    }
    m_arrEffects.push_back(pEffect);
    RtlLeaveCriticalSection(&m_CriticalSection);
    return 1;
}

// CD2 0x827A5050: updates and renders the enabled effects; one that is done and asks to be removed is removed.
void cPostProcessEffectsImpl::Render(void *pView)
{
    RtlEnterCriticalSection(&m_CriticalSection);
    for (std::vector<VFX::cPostProcessEffect *>::iterator it = m_arrEffects.begin(); it != m_arrEffects.end();)
    {
        VFX::cPostProcessEffect *pEffect = *it;
        if (pEffect->IsEnabled() && (!pEffect->Update() || !pEffect->Render(pView)))
        {
            if (pEffect->IsRemoveWhenDone())
            {
                pEffect->OnRemove();
                it = m_arrEffects.erase(it);
            }
            else
                ++it;
        }
        else
            ++it;
    }
    RtlLeaveCriticalSection(&m_CriticalSection);
}

namespace VFX
{
    cPostProcessEffects *cPostProcessEffects::GetInstance()
    {
        if (g_sPostProcessEffects)
            return g_sPostProcessEffects;
        g_sPostProcessEffects = new cPostProcessEffectsImpl;
        return g_sPostProcessEffects;
    }

    // Forced inline: CD2's deleting destructor (0x827A5240) contains this body. As in cNoiseVolumesControl, CD2 calls
    // GetInstance first and then tests the singleton itself, not the returned pointer.
    __forceinline cPostProcessEffectsControl::~cPostProcessEffectsControl()
    {
        cPostProcessEffects::GetInstance();
        if (g_sPostProcessEffects)
        {
            delete g_sPostProcessEffects;
            g_sPostProcessEffects = 0;
        }
        UnLinkMsg(RWS::iMsgRunningTick);
    }

    static RWS::CClassFactory::CRegistrar cPostProcessEffectsControlRegistrar(
        "cPostProcessEffectsControl", cPostProcessEffectsControl::MakeNew, 0x1c, false);
}
