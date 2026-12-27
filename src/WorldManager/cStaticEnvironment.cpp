// src/WorldManager/cStaticEnvironment.cpp
//
// Class: cStaticEnvironment (namespace: WorldManager). Set up automatically: no function is matched yet. The address
// range and the evidence for it are in config/splits.txt; RuffKing's object for it is cStaticEnvironment1.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/WorldManager/cStaticEnvironment.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/WorldManager/cStaticEnvironment.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "fun_runtime/inheritance_registrar.h"
#include "PHYSICS/cStaticBody.h"
#include "rws/classfactory.h"
#include "WorldManager/cStaticEnvironment.h"
#include "cd2/memory.h"
#include "rws/CResource.h"
#include "GameRenderer/cLODClump.h"
#include "Havok/hkAabbPhantom.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"

namespace WorldManager
{
    // CD2 0x83801544 (reference name).
    cStaticEnvironment *g_pCurrentRendered;

    const Fun_Runtime::cClass *cStaticEnvironment::ms_pcStaticEnvironmentClass = &cStaticEnvironment::StaticCreateClass();

    const Fun_Runtime::cClass &cStaticEnvironment::RetClass() const
    {
        return *ms_pcStaticEnvironmentClass;
    }

    bool cStaticEnvironment::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcStaticEnvironmentClass->IsA(c);
    }

    RWS::CAttributeHandler *cStaticEnvironment::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cStaticEnvironment(packet);
    }

    Fun_Runtime::cClass &cStaticEnvironment::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cStaticEnvironmentClass = new Fun_Runtime::cClass(0x3, "cStaticEnvironment", 0x2E0);
        return *cStaticEnvironmentClass;
    }

    static RWS::CClassFactory::CRegistrar cStaticEnvironmentRegistrar(
        "cStaticEnvironment", cStaticEnvironment::MakeNew, 0x2E0, false);

    // CD2 0x8300CB78: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cStaticEnvironmentcStaticBodyInheritRegistrar(
        WorldManager::cStaticEnvironment::StaticCreateClass(), PHYSICS::cStaticBody::StaticCreateClass());

    const char *cStaticEnvironment::RetClassName() const
    {
        return "cStaticEnvironment";
    }

    unsigned char cStaticEnvironment::RetResourceState()
    {
        return m_nResourceState;
    }

    void cStaticEnvironment::TermClump()
    {
        cGameBase::TermClump();
    }
}

// CD2 folds the shared base implementation into this translation unit.
void cGameBase::TickUpdate(float fDeltaTime)
{
    if (m_nNGBFlags & 1)
        ++m_nTickCount;
    UpdateCameraAlphaFading(fDeltaTime);
}

namespace WorldManager
{
    void cStaticEnvironment::ReCalculateResourceState()
    {
        m_nResourceState = 0x3F;
        if (m_apResources[1] && static_cast<RWS::CResource *>(m_apResources[1])->RetLoadingStatus() != 0)
            m_nResourceState &= ~2;
        if (m_apResources[2] && static_cast<RWS::CResource *>(m_apResources[2])->RetLoadingStatus() != 0)
            m_nResourceState &= ~4;
        if (m_apResources[3] && static_cast<RWS::CResource *>(m_apResources[3])->RetLoadingStatus() != 0)
            m_nResourceState &= ~8;
        if (m_apResources[0] && static_cast<RWS::CResource *>(m_apResources[0])->RetLoadingStatus() != 0)
            m_nResourceState &= ~1;
    }

    bool cStaticEnvironment::HasLoadedResources(eResourcesType resources)
    {
        return (m_nResourceState & resources) != 0;
    }

    // CD2 0x82808D38: primary slot 155 (cBody vf155). IDA name FindCollisionResource; RuffKing/Burn declare the
    // same virtual on cStaticEnvironment. Stores the collision resource payload into cStaticBody::m_pCollisionData.
    void cStaticEnvironment::FindCollisionResource(GOM::cObjectPrototype *)
    {
        m_pCollisionData = (PHYSICS::cColData *)static_cast<RWS::CResource *>(m_apResources[0])->GetResource();
    }

    // CD2 0x82808EB8: primary slot 7.
    bool cStaticEnvironment::EnterPhysicalState()
    {
        if (m_bBlockIsDisabled)
            return false;
        if (g_pCurrentRendered == this && !g_83094F99)
            return false;
        FindCollisionResource(0);
        if (m_pAABBPhantom->getWorld() == 0)
            PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->addPhantom(m_pAABBPhantom);
        return Ext_8268B3D8(this);
    }

    // CD2 0x82808F60: primary slot 27. Address helper Ext_823CF530 is ours.
    void cStaticEnvironment::LeavePhysicalState()
    {
        Ext_823CF530(m_pAABBPhantom);
        if (m_pAABBPhantom && m_pAABBPhantom->getWorld())
            PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removePhantom(m_pAABBPhantom);
        m_pCollisionData = 0;
        cBody::LeavePhysicalState();
    }

    // CD2 0x828090C8: primary slot 32.
    void cStaticEnvironment::LeaveRenderableState()
    {
        unsigned char nState = RetResourceState();
        if ((nState & 2) != 0 || (nState & 4) != 0 || (nState & 8) != 0)
        {
            const void *apResources[4] = { 0, 0, 0, 0 };
            for (int i = 1; i < 4; ++i)
                apResources[i - 1] = m_apResources[i] ? static_cast<RWS::CResource *>(m_apResources[i])->GetResource() : 0;
            Ext_822E3B98(m_pClump, apResources);
        }
        else
        {
            m_nNGBFlags &= ~2;
            if (m_pOwner)
                m_pOwner->LeaveChildRenderableState(this);
            Ext_826629C8(m_pClump);
        }
    }

    // CD2 0x828094D8: each priority only grows. The comparison is a subtraction (docs/matching-notes.md, "Float selection").
    void cStaticEnvironment::SetInstancePriority(float nNewPriority, bool bRenderable)
    {
        if (bRenderable)
            m_fRenderStreamingPriority = m_fRenderStreamingPriority - nNewPriority >= 0.0f ? m_fRenderStreamingPriority
                                                                                          : nNewPriority;
        else
            m_fStreamingPriority = m_fStreamingPriority - nNewPriority >= 0.0f ? m_fStreamingPriority : nNewPriority;
    }

    void cStaticEnvironment::SetVisibility(bool bVisibility)
    {
        // Two expansions of the inline SetVisibility, as CD2 has them: one call with the argument folded to false
        // gives one shared tail instead.
        if (!m_bBlockIsDisabled)
            m_pClump->SetVisibility(bVisibility);
        else
            m_pClump->SetVisibility(false);
    }
}
