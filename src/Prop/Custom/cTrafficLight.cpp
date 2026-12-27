// The shared cProp hierarchy now reproduces the inherited vptr stores exactly.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "gom/proto_registrar.h"
#include "Prop/cTrafficLight.h"
#include "rws/classfactory.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include <stddef.h>
#include <new>

namespace Prop
{
    // CD2 0x827475C8 unlinks the light before invoking cProp's destructor.
    // The inherited secondary bases are still incomplete in cProp's stand-in layout.
    cTrafficLight::~cTrafficLight()
    {
        if (m_pNextActive)
            m_pNextActive->m_pPrevActive = m_pPrevActive;
        if (m_pPrevActive)
            m_pPrevActive->m_pNextActive = m_pNextActive;
        else if (this == ms_pFirstActive)
            ms_pFirstActive = m_pNextActive;
    }

    Fun_Runtime::RetVal cTrafficLight::cTrafficLightPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    const Fun_Runtime::cClass &cTrafficLight::RetClass() const
    {
        return *ms_pcTrafficLightClass;
    }

    bool cTrafficLight::IsA(const Fun_Runtime::cClass &testClass) const
    {
        return ms_pcTrafficLightClass->IsA(testClass);
    }

    RWS::CAttributeHandler *cTrafficLight::SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory)
    {
        if (memory)
            return new (memory) cTrafficLight(prototype);
        return 0;
    }

    const char *cTrafficLight::RetClassName() const
    {
        return "cTrafficLight";
    }

    bool cTrafficLight::EnterRenderableState(eResourcesType eResources)
    {
        m_bFirstRender = true;
        return cProp::EnterRenderableState(eResources);
    }

    void cTrafficLight::LeaveRenderableState()
    {
        RemoveAllLights();
        cProp::LeaveRenderableState();
    }

    void cTrafficLight::UpdateRenderMatrix()
    {
        cProp::UpdateRenderMatrix();

        if (m_eCurrentColour != m_eNewColour || m_bFirstRender)
        {
            cTrafficLightPrototype *pPrototype = static_cast<cTrafficLightPrototype *>(m_pPrototype);
            unsigned int i = 0;
            while (i < pPrototype->m_nNumLights)
            {
                if (m_bLightActive && !m_bIsBroken)
                    AddLight(i, m_eNewColour);
                ++i;
            }

            m_bLightActive = true;
            m_bFirstRender = false;
            m_eCurrentColour = m_eNewColour;
        }
    }

    void cTrafficLight::vf338()
    {
        Prop::cProp::vf338();
    }

    RWS::CAttributeHandler *cTrafficLight::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        cTrafficLightPrototype *p = new cTrafficLightPrototype(packet);
        if (p)
        {
            p->m_nNumLights = 0;
            p->m_nTrafficLightType = -1;
            return p;
        }
        return 0;
    }

    Fun_Runtime::cClass &cTrafficLight::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTrafficLightClass = new Fun_Runtime::cClass(0xD431, "cTrafficLight", 0xE60);
        return *cTrafficLightClass;
    }

    const Fun_Runtime::cClass *cTrafficLight::ms_pcTrafficLightClass = &cTrafficLight::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cTrafficLightcPropInheritRegistrar(
        cTrafficLight::StaticCreateClass(), cProp::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cTrafficLightRegistrar(
        "cTrafficLight", cTrafficLight::MakeNew, 0xE60, false);

    // CD2 0x82FFC3A8: class descriptor and placement factory.
    static GOM::cProtoRegistrar cTrafficLightSpawningRegistrar(
        cTrafficLight::StaticCreateClass(), cTrafficLight::SpawnFromPrototype);
}
