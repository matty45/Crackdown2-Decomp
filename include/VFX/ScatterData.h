// The scatter's data files as cScatter.cpp reads them: a ".scat" file (ScatterHeader, its quad tree and groups) and a
// "SCATMESH" resource (ScatterMeshHeader). The header's and the tree's members are Burn's (cscatter.cpp); STAND-IN: the
// reference builds do not describe the group, the sub-group, the chunk and the mesh header, so their members' names are
// ours, from the offsets CD2's code reads.
#ifndef VFX_SCATTERDATA_H
#define VFX_SCATTERDATA_H

#include <xtl.h>
#include "cd2/layout.h"

namespace VFX
{
    struct ScatterMesh;
    struct ScatterCacheInfo;
    struct ScatterChunk;

    struct ScatterQuadTreeNode
    {
        union
        {
            struct
            {
                XMVECTOR BoundBoxMin;
                XMVECTOR BoundBoxMax;
            };
            struct
            {
                unsigned int Flags;
                unsigned int _Pad[2];
                ScatterQuadTreeNode *NextVisible;
                unsigned int _Pad2[3];
                unsigned short FirstGroup;
                unsigned short NumGroups;
            };
        };
        union
        {
            unsigned int ChildOffset[4];
            ScatterQuadTreeNode *Child[4];
        };

        CD2_LAYOUT_CHECKS(ScatterQuadTreeNode,
            CD2_SIZE(ScatterQuadTreeNode, 0x30)
            CD2_OFFSET(ScatterQuadTreeNode, FirstGroup, 0x1C)
            CD2_OFFSET(ScatterQuadTreeNode, Child, 0x20))
    };

    // 0x28 bytes (0x827AB000 scales the groups' first sub-group by it).
    struct ScatterSubGroup
    {
        unsigned char m_unmodelled0[0x28];
    };

    struct ScatterGroup
    {
        union
        {
            unsigned int MeshName;      // the hash the file stores
            const ScatterMesh *Mesh;    // what cScatter::LinkMeshes puts in its place
        };
        unsigned char m_unmodelled4[0xE - 0x4];
        unsigned char Linked : 1;
        unsigned char : 7;
        unsigned char m_unmodelledF;
        union
        {
            unsigned int FirstSubGroup;
            ScatterSubGroup *SubGroups;
        };
        union
        {
            unsigned int NodeIndex;
            ScatterQuadTreeNode *Node;
        };
        unsigned char m_unmodelled18[0x20 - 0x18];

        CD2_LAYOUT_CHECKS(ScatterGroup,
            CD2_SIZE(ScatterGroup, 0x20)
            CD2_OFFSET(ScatterGroup, SubGroups, 0x10)
            CD2_OFFSET(ScatterGroup, Node, 0x14))
    };

    struct ScatterHeader
    {
        enum { MAGIC = 0x53435408 };        // "SCT", version 8

        union
        {
            unsigned int Magic;
            unsigned int Identifier;    // the hash of the level's name, once loaded
        };
        unsigned int NumNodes;
        unsigned int NumGroups;
        unsigned int NumSubGroups;
        unsigned int NumChunks;
        union
        {
            unsigned int ChunkSize;
            ScatterCacheInfo *CacheInfo;
        };
        unsigned int NumObjects;
        unsigned int NumIndices;
        union
        {
            unsigned int NodesOffset;
            ScatterQuadTreeNode *Nodes;
        };
        union
        {
            unsigned int GroupsOffset;
            ScatterGroup *Groups;
        };
        union
        {
            unsigned int SubGroupsOffset;
            ScatterSubGroup *SubGroups;
        };
        union
        {
            unsigned int ChunksOffset;
            ScatterChunk *Chunks;
        };
        unsigned int ObjectsOffset;
        union
        {
            unsigned int IndicesOffset;
            unsigned short *Indices;
        };
        ScatterHeader *Next;
        ScatterQuadTreeNode *FirstVisible;
        D3DIndexBuffer IndexBuffer;

        CD2_LAYOUT_CHECKS(ScatterHeader,
            CD2_SIZE(ScatterHeader, 0x60)
            CD2_OFFSET(ScatterHeader, CacheInfo, 0x14)
            CD2_OFFSET(ScatterHeader, ObjectsOffset, 0x30)
            CD2_OFFSET(ScatterHeader, Next, 0x38)
            CD2_OFFSET(ScatterHeader, IndexBuffer, 0x40))
    };

    // The file's two texture names are replaced by the textures loaded under them.
    struct ScatterMeshHeader
    {
        enum { MAGIC = 0x53434D01 };        // "SCM", version 1

        unsigned int Magic;
        unsigned char m_unmodelled4[0xC - 0x4];
        unsigned int VertexBufferLength;
        unsigned char m_unmodelled10[0x50 - 0x10];
        union
        {
            char TextureName[0x40];
            struct
            {
                D3DTexture *Texture;
                unsigned int m_unmodelled54;
                D3DTexture *NormalMapTexture;
                unsigned int m_unmodelled5C;
                D3DVertexBuffer VertexBuffer;
            };
        };
        char NormalMapTextureName[0x40];

        CD2_LAYOUT_CHECKS(ScatterMeshHeader,
            CD2_SIZE(ScatterMeshHeader, 0xD0)
            CD2_OFFSET(ScatterMeshHeader, Texture, 0x50)
            CD2_OFFSET(ScatterMeshHeader, NormalMapTexture, 0x58)
            CD2_OFFSET(ScatterMeshHeader, VertexBuffer, 0x60)
            CD2_OFFSET(ScatterMeshHeader, NormalMapTextureName, 0x90))
    };
}

#endif
