// VFX::cScatterMeshResources: names the meshes the scatter places, with their distances (Burn's cScatter.h, whose layout
// and names CD2's code fits: MakeNew 0x827AA2A8, HandleAttributes 0x8224C280).
#ifndef VFX_cScatterMeshResources_H
#define VFX_cScatterMeshResources_H

#include <float.h>
#include "cd2/memory.h"
#include "fun_runtime/map.h"
#include "rws/attributes.h"

namespace VFX
{
    struct ScatterMeshHeader;

    struct ScatterMesh
    {
        unsigned int NumLODs;
        const ScatterMeshHeader *pLOD[4];
        float LODMinDistance;
        float LODMaxDistance;
        float LODRecipRange;
        float LODAlphaFalloff;
        float MeshLODRecip;
        unsigned int ShaderTypeExtra;
        unsigned int SoundName;
        unsigned int MaskBit;
        char Name[32];
        ScatterMesh *Next;

        ScatterMesh() : NumLODs(0), LODMinDistance(50.0f), LODMaxDistance(500.0f), LODRecipRange(1.0f / (500.0f - 50.0f)),
            LODAlphaFalloff(0.1f), MeshLODRecip(1.0f / 80.0f), ShaderTypeExtra(0), SoundName(0), MaskBit(0), Next(0)
        {
            pLOD[0] = 0;
            pLOD[1] = 0;
            pLOD[2] = 0;
            pLOD[3] = 0;
            Name[0] = 0;
        }

        CD2_LAYOUT_CHECKS(ScatterMesh,
            CD2_SIZE(ScatterMesh, 0x58)
            CD2_OFFSET(ScatterMesh, LODMinDistance, 0x14)
            CD2_OFFSET(ScatterMesh, ShaderTypeExtra, 0x28)
            CD2_OFFSET(ScatterMesh, Name, 0x34)
            CD2_OFFSET(ScatterMesh, Next, 0x54))
    };

    class cScatterMeshResources : public RWS::CAttributeHandler
    {
    private:
        typedef Fun_Runtime::cMap<unsigned int, ScatterMesh> ScatterMeshMap;

        ScatterMesh *m_pMeshes;

        static ScatterMeshMap ms_MeshMap;           // CD2 0x838F6624
        static ScatterMesh *ms_pMaskBitMesh[32];    // CD2 0x8377B500
        static float ms_LODMaxDistance;
        static unsigned int ms_NextMaskBit;         // CD2 0x838011C8

        bool ProcessResource(const RWS::RWSGUID &resource_id);
        virtual void HandleAttributes(const RWS::CAttributePacket &);

    public:
        cScatterMeshResources() : m_pMeshes(0) {}
        // CD2's deleting wrapper 0x827AB180 stores the derived vptr.
        virtual ~cScatterMeshResources() {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        enum LoadParameterTypes
        {
            CMD_Fade_Min_Distance = 0,
            CMD_Fade_Max_Distance = 1,
            CMD_Fade_Falloff_Range = 2,
            CMD_Mesh_LOD_Distance = 3,
            CMD_Animation_Type = 4,
            CMD_Sound_Name = 5,
            CMD_Vertex_Lighting = 6         // CD2's own; the name is ours, after the shader define it selects
        };
        static const ScatterMesh *GetMesh(unsigned int name)
        {
            ScatterMeshMap::const_iterator it = ms_MeshMap.find(name);
            if (it != ms_MeshMap.end())
                return &it->second;
            return 0;
        }
        static const ScatterMesh *GetMeshForMaskBit(unsigned int bit) { return ms_pMaskBitMesh[bit]; }

        CD2_LAYOUT_CHECKS(cScatterMeshResources,
            CD2_SIZE(cScatterMeshResources, 0x1C)
            CD2_OFFSET(cScatterMeshResources, m_pMeshes, 0x18))
    };
}

#endif
