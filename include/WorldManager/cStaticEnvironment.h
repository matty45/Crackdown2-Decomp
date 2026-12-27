#include "rws/attributes.h"
// WorldManager::cStaticEnvironment: STAND-IN with reference base order; own storage is opaque.
// StaticCreateClass (0x82808988) builds cClass(0x3, "cStaticEnvironment", 0x2E0); 0x2E0 is the size its registrar gives.
#ifndef WORLDMANAGER_CSTATICENVIRONMENT_H
#define WORLDMANAGER_CSTATICENVIRONMENT_H

#include "fun_runtime/class.h"
#include "PHYSICS/cStaticBody.h"
#include "WorldManager/cFadeInOutInterface.h"
#include "fun_runtime/safedeletablepointer.h"

namespace GOM
{
    class cObjectPrototype;
}
class hkAabbPhantom;
namespace GameRenderer { class cLODClump; }

namespace WorldManager
{
    // CD2 0x823CF530: the helper LeavePhysicalState passes the collector phantom to (address name is ours).
    void Ext_823CF530(hkAabbPhantom *pPhantom);
    // CD2 0x822E3B98: cLODClump's resource-array entry point (the member's name belongs to another file).
    void Ext_822E3B98(GameRenderer::cLODClump *pClump, const void *const *pResources);
    // CD2 0x826629C8: cLODClump's teardown entry point (the member's name belongs to another file).
    void Ext_826629C8(GameRenderer::cLODClump *pClump);
    // CD2 0x8268B3D8: the static body's physical-state entry helper (address name is ours).
    bool Ext_8268B3D8(cNonGameBase *pObject);

    class cStaticEnvironment : public PHYSICS::cStaticBody, public ResourceManager::cStreamingResourceClient, public cFadeInOutInterface
    {
    public:
        // CD2 factory 0x82808918 passes the packet to constructor 0x822A3D30.
        cStaticEnvironment(const RWS::CAttributePacket &);
        virtual ~cStaticEnvironment();
        // CD2 primary slot 155 (cBody vtable slot; cBody/cStaticBody hold nullsub 0x82580578). IDA names 0x82808D38
        // ?FindCollisionResource@cStaticEnvironment@WorldManager@@UAAXPAVcObjectPrototype@GOM@@@Z; RuffKing/Burn
        // declare the same virtual on cStaticEnvironment.
        virtual void FindCollisionResource(GOM::cObjectPrototype *pPrototype);
        // CD2 primary slots 7/27 (0x82808EB8/0x82808F60); reference names.
        virtual bool EnterPhysicalState();
        virtual void LeavePhysicalState();
        virtual bool HasLoadedResources(eResourcesType);
        // CD2 primary slot 32 (0x828090C8); reference name.
        virtual void LeaveRenderableState();
        virtual unsigned char RetResourceState();
        virtual void TermClump();
        virtual void ReCalculateResourceState();
        // RuffKing name (not virtual there either); CD2 0x828094D8.
        void SetInstancePriority(float nNewPriority, bool bRenderable);
        // RuffKing name (not virtual there either); CD2 0x82809550 has three direct callers.
        void SetVisibility(bool bVisibility);
        // CD2 0x82808970: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x828088A8 / 0x828088B8: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcStaticEnvironmentClass;
        static Fun_Runtime::cClass &StaticCreateClass();
    public:
        // CD2 constructor installs the streaming/fade bases at +0x260/+0x26C before own fields.
        // Reference flags; CD2 constructor 0x822A3D30 clears all four bytes, and the resource query reads +0x287.
        bool m_bRenderable;
        bool m_bBlockIsDisabled;
        bool m_bInActiveRenderRegion;
        unsigned char m_nResourceState;
        // Reference member order, confirmed by CD2 constructor 0x822A3D30 and resource-state callback 0x828093C0.
        const char *m_sEnvBlockName;
        Fun_Runtime::cSafeDeletablePointer<RWS::CResource> m_apResources[4];
        unsigned char m_unmodelled2CC[0x2D0 - 0x2CC];
        // CD2 constructor 0x822A3D30 clears it; CreateCollectorPhantom (0x82808FC8) and LeavePhysicalState
        // (0x82808F60) test/store it, and LeavePhysicalState reads its hkWorldObject::m_world at +8.
        hkAabbPhantom *m_pAABBPhantom; // 0x2D0
        unsigned char m_unmodelled2D4[0x2E0 - 0x2D4];
        CD2_LAYOUT_CHECKS(cStaticEnvironment,
            CD2_SIZE(cStaticEnvironment, 0x2E0)
            CD2_OFFSET(cStaticEnvironment, m_bRenderable, 0x284)
            CD2_OFFSET(cStaticEnvironment, m_bBlockIsDisabled, 0x285)
            CD2_OFFSET(cStaticEnvironment, m_bInActiveRenderRegion, 0x286)
            CD2_OFFSET(cStaticEnvironment, m_nResourceState, 0x287)
            CD2_OFFSET(cStaticEnvironment, m_sEnvBlockName, 0x288)
            CD2_OFFSET(cStaticEnvironment, m_apResources, 0x28C)
            CD2_OFFSET(cStaticEnvironment, m_pAABBPhantom, 0x2D0))
    };

    // Reference names: g_pCurrentRendered is the environment currently rendered (CD2 0x83801544). The byte at
    // CD2 0x83094F99 gates it; no name was recovered, so the address name stands in.
    extern cStaticEnvironment *g_pCurrentRendered;
    extern unsigned char g_83094F99;
}

#endif // WORLDMANAGER_CSTATICENVIRONMENT_H
