// GOM::cObjectPrototype: the prototype (spawn template) every game class's prototype derives from, and its
// ResourceManager::cStreamingResourceClient base. Bases and size (0x70) from the RuffKing and Burn PDBs; confirmed in CD2:
// - the constructor (0x826546E8) takes only the packet (Burn's signature; RuffKing adds a bool) and stores this
//   class's vptrs at 0 (0x8212CF70) and 0x18 (0x821327A4);
// - its one caller is cNonGameBase::cNonGameBasePrototype's constructor (0x82654118), which every prototype chain
//   reaches (chase, flocket and helicopter prototypes, the last directly);
// - 0x821327A4 is also every derived prototype's vtable at 0x18: none overrides the client's virtuals, so the linker
//   folded the identical copies (config/symbol_aliases.txt).
// The client's vtable has 8 slots in CD2 where the PDBs have 6. Slots 0-2 and 5-7 carry RuffKing's names in RuffKing's
// order (slot 2's body tests the resource-state byte as HasLoadedResources does; slots 5 and 6 are empty); slots 3 and
// 4 are CD2's and unnamed. Field layout differs between RuffKing and Burn; only the resource-state byte and the local
// AABB are placed from CD2's code. The AABB (Burn's m_LocalAABB) makes the class 16-byte aligned, so a derived
// prototype's size rounds up to a multiple of 16 (cAiPlayerPrototype: fields end at 0x84, CD2 allocates 0x90).
#ifndef GOM_OBJECT_PROTOTYPE_H
#define GOM_OBJECT_PROTOTYPE_H

#include "rws/attributes.h"
#include "cd2/layout.h"
#include "fun_runtime/aabb.h"

// RuffKing's enumerators (exported.h; ResourceManager/cResourceCatalogueEntry.h).
enum eResourcesType
{
    eRes_Physical = 1,
    eRes_Render_LOD1 = 2,
    eRes_Render_LOD2 = 4,
    eRes_Render_LOD3 = 8,
    eRes_Render_LOD4 = 16,
    eRes_Render_All = 30,
    eRes_Other = 32,
    eRes_All = 63,
};
enum eResourceLoadStatus
{
    eRLS_Loaded = 0,
    eRLS_Requested,
    eRLS_InRequestQueue,
    eRLS_Loading,
    eRLS_Inflating,
    eRLS_LoadedPendingFixup,
    eRLS_Cancelled,
    eRLS_NotLoaded,
    eRLS_ToBeUnloaded,
    eRLS_InvalidResource,
};

namespace RWS { class CResource; }

namespace ResourceManager
{
    class cStreamingResourceClient
    {
    protected:
        float m_fStreamingPriority;
        float m_fRenderStreamingPriority;

    public:
        cStreamingResourceClient();
        virtual bool RequestResources(eResourcesType, bool);
        virtual eResourceLoadStatus CheckResources(eResourcesType);
        virtual bool HasLoadedResources(eResourcesType);
        virtual void Slot3();
        virtual void Slot4();
        virtual void NotifyResourceUnload(RWS::CResource &);
        virtual void NotifyResourceLoaded(RWS::CResource &);
        virtual void ReCalculateResourceState();

        CD2_LAYOUT_CHECKS(cStreamingResourceClient,
            CD2_SIZE(cStreamingResourceClient, 0xC))
    };
}

namespace GOM
{
    class cObjectPrototype : public RWS::CAttributeHandler, public ResourceManager::cStreamingResourceClient
    {
    private:
        unsigned char m_pad24[0x34 - 0x24];
    public:
        // RuffKing's name and offset; cNonGameBase::RetProtoTypeName (0x82652EA0) returns it.
        const char *m_pName;              // 0x34
    private:
        unsigned char m_pad38[0x44 - 0x38];
        unsigned char m_nResourceState;   // 0x44: HasLoadedResources (0x82655540) tests it
        unsigned char m_pad45[0x50 - 0x45];
    public:
        // Read directly by the objects (cEquipment::SetUpPointsOfInterest, 0x82605010).
        Fun_Runtime::tAABB m_LocalAABB;   // 0x50: the constructor (0x826546E8) stores both vectors

        // RuffKing's name (a class of flags there); cNonGameBase::RetResourceState (0x82653FA8) returns the byte.
        unsigned char RetResourceState() const { return m_nResourceState; }
        // CD2 0x826546E8, called by cNonGameBase::cNonGameBasePrototype's constructor only.
        cObjectPrototype(const RWS::CAttributePacket &);
        virtual ~cObjectPrototype();
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual void PropagateAttributes();
        virtual bool HandleDataInNewDesignBuild();
        virtual bool RequestResources(eResourcesType, bool);
        virtual eResourceLoadStatus CheckResources(eResourcesType);
        virtual bool HasLoadedResources(eResourcesType);
        virtual void Slot3();
        virtual void Slot4();
        virtual void NotifyResourceUnload(RWS::CResource &);
        virtual void NotifyResourceLoaded(RWS::CResource &);
        virtual void ReCalculateResourceState();

        // CD2: cObjectPrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Init(RWS::CAttributePacket const &);
    public:
        CD2_LAYOUT_CHECKS(cObjectPrototype,
            CD2_SIZE(cObjectPrototype, 0x70)
            CD2_OFFSET(cObjectPrototype, m_pName, 0x34)
            CD2_OFFSET(cObjectPrototype, m_nResourceState, 0x44)
            CD2_OFFSET(cObjectPrototype, m_LocalAABB, 0x50))
    };
}

#endif // GOM_OBJECT_PROTOTYPE_H
