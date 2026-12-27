// VFX::cScatter: draws the grass and debris scattered over the level (Burn's cScatter.h, whose members and order CD2's
// constructor 0x827AB490 fits: CD2 has twice the shader types and no statistics).
#ifndef VFX_CSCATTER_H
#define VFX_CSCATTER_H

#include <xtl.h>
#include <xnamath.h>
#include <float.h>
#include "rws/attributes.h"
#include "GDb/cDebugPageHandler.h"
#include "VFX/ScatterData.h"

namespace VFX
{
    class cShader;
    struct ChunkInfo;

    struct ChunkCacheEntry
    {
        enum { STATUS_FREE = 0, STATUS_LOADING = 2, STATUS_EVICTED = 3 };   // names ours

        unsigned int Status;
        unsigned int LastUse;
        float Fade;
        ChunkInfo *Info;

        ChunkCacheEntry() : Status(0), LastUse(0), Fade(0.0f), Info(0) {}

        CD2_LAYOUT_CHECKS(ChunkCacheEntry, CD2_SIZE(ChunkCacheEntry, 0x10))
    };

    struct ChunkInfo
    {
        ScatterHeader *Scatter;
        unsigned short Chunk;
        unsigned char Visible;
        unsigned char CancelFlags;
        float Distance;
        ChunkCacheEntry *CacheEntry;

        ChunkInfo() : Scatter(0), Chunk(0xFFFF), Visible(0), CancelFlags(0), Distance(FLT_MAX), CacheEntry(0) {}
        ~ChunkInfo()
        {
            if (CacheEntry)
            {
                CacheEntry->Status = 3;
                CacheEntry->LastUse = 0;
                CacheEntry->Fade = 0.0f;
                CacheEntry->Info = 0;
            }
        }

        CD2_LAYOUT_CHECKS(ChunkInfo,
            CD2_SIZE(ChunkInfo, 0x10)
            CD2_OFFSET(ChunkInfo, Distance, 0x8))
    };

    struct ScatterCacheInfo
    {
        void *File;
        ChunkInfo *Info;
        volatile long OutstandingLoadRequests;  // volatile: UnloadScatter (0x827AC158) reads it after each Sleep; so in Burn

        ScatterCacheInfo(void *const file, const unsigned int num_chunks, ScatterHeader *scatter)
            : File(file), OutstandingLoadRequests(0)
        {
            Info = new ChunkInfo[num_chunks];
            for (unsigned int i = 0; i < num_chunks; ++i)
            {
                Info[i].Scatter = scatter;
                Info[i].Chunk = i;
            }
        }
        ~ScatterCacheInfo()
        {
            CloseHandle(File);
            delete[] Info;
        }

        CD2_LAYOUT_CHECKS(ScatterCacheInfo, CD2_SIZE(ScatterCacheInfo, 0xC))
    };

    __declspec(align(16)) class cScatter : public RWS::CAttributeHandler, public GDb::cDebugPageHandler
    {
    public:
        // Burn's names; the shader's defines (InitShaders, 0x827AC388) give the values CD2 moved or added.
        enum ShaderType
        {
            ShaderType_NormalMap = 1,
            ShaderType_DoubleSided = 2,
            ShaderType_AlphaTest = 4,
            ShaderType_Interior = 8,
            ShaderType_NormalDepth = 16,
            ShaderType_VertexLighting = 32,
            ShaderType_Anim_Shift = 6,
            ShaderType_Anim_Mask = 64,
            Num_ShaderTypes = 128,
            Num_ShaderDeclTypes = 2
        };
        enum ShaderAnimType
        {
            ShaderAnimType_None = 0,
            ShaderAnimType_Grass
        };
        struct ExportBufferRange
        {
            const ScatterGroup *Group;
            const ScatterMeshHeader *Mesh;
            unsigned int BufferOffset;
            unsigned int PredicationObjectCount[3];
            float Alpha;
        };
        struct ScatterGrassAnimVSVars
        {
            XMVECTOR NoiseUVScaleOffset;
            XMVECTOR Time;
            XMVECTOR DirX;
            XMVECTOR DirZ;
            XMVECTOR PhaseScaleX;
            XMVECTOR PhaseScaleZ;
            XMVECTOR NoiseScale;
        };
        enum LoadParameterTypes
        {
            CMD_Noise_UScale = 0,
            CMD_Noise_VScale,
            CMD_Noise_UScroll,
            CMD_Noise_VScroll,
            CMD_Sin_Frequency_1,
            CMD_Sin_Frequency_2,
            CMD_Sin_Frequency_3,
            CMD_Sin_Frequency_4,
            CMD_Sin_DirectionX_1,
            CMD_Sin_DirectionZ_1,
            CMD_Sin_DirectionX_2,
            CMD_Sin_DirectionZ_2,
            CMD_Sin_DirectionX_3,
            CMD_Sin_DirectionZ_3,
            CMD_Sin_DirectionX_4,
            CMD_Sin_DirectionZ_4,
            CMD_Sin_Phase_Scale_X_1,
            CMD_Sin_Phase_Scale_Z_1,
            CMD_Sin_Phase_Scale_X_2,
            CMD_Sin_Phase_Scale_Z_2,
            CMD_Sin_Phase_Scale_X_3,
            CMD_Sin_Phase_Scale_Z_3,
            CMD_Sin_Phase_Scale_X_4,
            CMD_Sin_Phase_Scale_Z_4,
            CMD_Sin_Time_Scale,
            CMD_Sin_Noise_Scale
        };

    private:
        ScatterHeader *m_pScatter;
        D3DVertexShader *m_pScatterVertexShader[Num_ShaderTypes];
        D3DPixelShader *m_pScatterPixelShader[Num_ShaderTypes];
        cShader *m_pScatterUnpackShader;
        cShader *m_pScatterUnpackIndexedShader;
        D3DVertexDeclaration *m_pScatterVertexDecl[Num_ShaderDeclTypes];
        D3DVertexDeclaration *m_pScatterUnpackVertexDecl;
        D3DVertexBuffer *m_pScatterUnpackBuffer;
        D3DVertexBuffer m_ObjectVertexBuffer;
        D3DTexture *m_pGrassAnimTexture;
        void *m_pScatterUnpackPtr;
        void *m_pObjectChunkBuffer;
        unsigned int m_ScatterUnpackBufferSize;
        ChunkCacheEntry *m_pChunkCache;
        ChunkCacheEntry **m_pFreeChunks;
        ChunkCacheEntry **m_pFreeChunksPtr;
        ChunkInfo *m_pCurrentChunkInfo;
        unsigned int m_Frame;
        bool m_Scissor;
        bool m_ShowBoundBoxes;
        bool m_UseAlphaToCoverage;
        bool m_EnableDepthPass;
        bool m_Enabled;
        bool m_EnableSubSplit;
        unsigned long *m_pSubGroupPredication;
        float m_GrassAnimUScroll;
        float m_GrassAnimVScroll;
        float m_GrassAnimSinSpeed;
        float m_GrassAnimNoiseScale;
        float m_AlphaBrightness;
        ScatterGrassAnimVSVars m_GrassAnimVars;
        XMVECTOR m_GrassAnimFrequency;
        XMVECTOR m_GrassAnimPhaseScaleX;
        XMVECTOR m_GrassAnimPhaseScaleZ;
        ExportBufferRange *m_pExportRanges;
        ExportBufferRange *m_pExportRangesEnd;
        unsigned int m_NonStreamedDataSize;

        static cScatter *ms_pInstance;                  // CD2 0x838011B8
        static volatile long ms_OutstandingLoadRequests;    // volatile: Burn's declaration; CD2 0x838011C0
        static const unsigned int msc_MaxChunks = 32;

        ScatterHeader *LoadScatter(const char *fname, unsigned int id);
        void UnloadScatter(unsigned int id);
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        void InitShaders(bool reload, bool revert);
        void TermShaders(bool reload);
        // Ours: the constructor and HandleAttributes both end with these three products.
        void UpdateGrassAnimVars()
        {
            m_GrassAnimVars.PhaseScaleX = XMVectorMultiply(m_GrassAnimPhaseScaleX, m_GrassAnimFrequency);
            m_GrassAnimVars.PhaseScaleZ = XMVectorMultiply(m_GrassAnimPhaseScaleZ, m_GrassAnimFrequency);
            m_GrassAnimVars.NoiseScale = XMVectorScale(m_GrassAnimFrequency, m_GrassAnimNoiseScale);
        }
        static bool CompareChunkVisibility(const ChunkInfo *chunk_a, const ChunkInfo *chunk_b);
        static bool CompareEvictionCandidates(const ChunkCacheEntry *chunk_a, const ChunkCacheEntry *chunk_b);
        static void EnableScissor(void *pObjectUntyped, wchar_t *sArgs);
        static void EnableBoundBoxes(void *pObjectUntyped, wchar_t *sArgs);
        static void EnableAlphaToCoverage(void *pObjectUntyped, wchar_t *sArgs);
        static void EnableDepthPass(void *pObjectUntyped, wchar_t *sArgs);
        static void EnableScatter(void *pObjectUntyped, wchar_t *sArgs);
        static void EnableSubSplit(void *pObjectUntyped, wchar_t *sArgs);
        static void SetAlphaBrightness(void *pObjectUntyped, wchar_t *sArgs);

    public:
        // CD2 0x827AB490: factory calls construction out of line without a packet.
        cScatter();
        virtual ~cScatter();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Primary table 0x8214E414, slot 11.
        virtual const char *RetClassName() const;
        void Synchronise();
        void LinkMeshes();
        void LevelLoaded(const wchar_t *name);
        // Burn's also takes the filter; CD2 reads the global its caller fills.
        void ReloadShaders(bool revert);
        static cScatter *RetInstance() { return ms_pInstance; }

        CD2_LAYOUT_CHECKS(cScatter,
            CD2_SIZE(cScatter, 0x550)
            CD2_OFFSET(cScatter, m_pScatterUnpackShader, 0x420)
            CD2_OFFSET(cScatter, m_pGrassAnimTexture, 0x458)
            CD2_OFFSET(cScatter, m_pSubGroupPredication, 0x484)
            CD2_OFFSET(cScatter, m_GrassAnimVars, 0x4A0)
            CD2_OFFSET(cScatter, m_NonStreamedDataSize, 0x548))
    };
}

#endif // VFX_CSCATTER_H
