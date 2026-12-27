// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <xgraphics.h>
#include "VFX/cScatter.h"
#include "VFX/cScatterMeshResourceHandler.h"
#include "VFX/cScatterMeshResources.h"
#include "VFX/cScatterMeshShaders.h"
#include "VFX/VFXShader.h"
#include "VFX/VFXTexture.h"
#include "Cmd/cConsoleCommand.h"
#include "Renderer/Display.h"
#include "Renderer/ShaderReload.h"
#include "cd2/memory.h"
#include "fun_runtime/allocator_impl.h"
#include "fun_runtime/discerror.h"
#include "fun_runtime/hash.h"
#include "fun_runtime/heap.h"
#include "fun_runtime/maths.h"
#include "fun_runtime/Platform.h"
#include "rw/core/hash.h"
#include "rws/classfactory.h"
#include "rws/CResourceManager.h"
#include "rws/systemcommands.h"
#include "rws/time.h"

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    static const D3DVERTEXELEMENT9 sc_ScatterVertexElements[9] =
    {
        { 0, 0, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 8 },
        { 0, 4, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 9 },
        { 0, 8, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 10 },
        { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        { 0, 16, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 1, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 1 },
        { 1, 12, D3DDECLTYPE_DEC3N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
        { 1, 16, D3DDECLTYPE_FLOAT16_2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    static const D3DVERTEXELEMENT9 sc_ScatterNormalMapVertexElements[10] =
    {
        { 0, 0, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 8 },
        { 0, 4, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 9 },
        { 0, 8, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 10 },
        { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        { 0, 16, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 1, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 1 },
        { 1, 12, D3DDECLTYPE_DEC3N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
        { 1, 16, D3DDECLTYPE_FLOAT16_2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        { 1, 20, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TANGENT, 0 },
        D3DDECL_END()
    };
    static const D3DVERTEXELEMENT9 sc_ScatterUnpackElements[4] =
    {
        { 0, 0, D3DDECLTYPE_FLOAT16_4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 8, D3DDECLTYPE_DEC4N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END()
    };

    RWS::CAttributeHandler *cScatter::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cScatter;
    }

    const char *cScatter::RetClassName() const
    {
        return "cScatter";
    }

    static RWS::CClassFactory::CRegistrar cScatterRegistrar(
        "cScatter", cScatter::MakeNew, 0x550, false);

    RWS::CAttributeHandler *cScatterMeshResources::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cScatterMeshResources;
    }

    const char *cScatterMeshResources::RetClassName() const
    {
        return "cScatterMeshResources";
    }

    static RWS::CClassFactory::CRegistrar cScatterMeshResourcesRegistrar(
        "cScatterMeshResources", cScatterMeshResources::MakeNew, 0x1c, false);

    cScatterMeshResources::ScatterMeshMap cScatterMeshResources::ms_MeshMap;
    ScatterMesh *cScatterMeshResources::ms_pMaskBitMesh[32];
    float cScatterMeshResources::ms_LODMaxDistance;
    unsigned int cScatterMeshResources::ms_NextMaskBit;
    cScatter *cScatter::ms_pInstance;
    volatile long cScatter::ms_OutstandingLoadRequests;     // volatile: see the header

    static cScatterMeshResourceHandler s_ScatterMeshResourceHandler;
    static Cmd::cConsoleCommand s_ScissorCmd;
    static Cmd::cConsoleCommand s_BoundBoxCmd;
    static Cmd::cConsoleCommand s_AlphaToCoverageCmd;
    static Cmd::cConsoleCommand s_DepthPassCmd;
    static Cmd::cConsoleCommand s_EnableCmd;
    static Cmd::cConsoleCommand s_SubSplitCmd;
    static Cmd::cConsoleCommand s_AlphaBrightnessCmd;

    // CD2 0x827AA590.
    bool cScatterMeshResourceHandler::IsHandled(const char *psType)
    {
        return strcmp(psType, "SCATMESH") == 0;
    }

    // CD2 0x827AAE68: a file without the texture leaves none.
    void cScatterMeshResourceHandler::LoadTexture(const char *name, D3DTexture **texture)
    {
        D3DDevice *pDevice = g_Display.GetDevice();
        if (*name)
        {
            char szFileName[MAX_PATH];
            sprintf_s(szFileName, "d:\\VFX\\%s.dds", name);
            if (SUCCEEDED(LoadVFXTexture(pDevice, szFileName, texture)))
                return;
        }
        *texture = 0;
    }

    // CD2 0x827AAEE8.
    void *cScatterMeshResourceHandler::Load(const char *, const char *, const char *, RwStream *pStream,
        unsigned int uiStreamSize, unsigned int &uiResourceSize)
    {
        uiResourceSize = uiStreamSize;
        ScatterMeshHeader *pMesh =
            static_cast<ScatterMeshHeader *>(Fun_Runtime::FunMalloc_Contiguous(uiStreamSize, PAGE_READWRITE));
        RwStreamRead(pStream, pMesh, uiStreamSize);
        if (pMesh->Magic == ScatterMeshHeader::MAGIC)
        {
            LoadTexture(pMesh->TextureName, &pMesh->Texture);
            LoadTexture(pMesh->NormalMapTextureName, &pMesh->NormalMapTexture);
            XGSetVertexBufferHeader(pMesh->VertexBufferLength, D3DUSAGE_CPU_CACHED_MEMORY, 0, sizeof(ScatterMeshHeader),
                &pMesh->VertexBuffer);
            XGOffsetResourceAddress(&pMesh->VertexBuffer, pMesh);
            return pMesh;
        }
        delete pMesh;
        return 0;
    }

    // CD2 0x827AAF98.
    bool cScatterMeshResourceHandler::UnLoad(const char *, void *pResource, unsigned int)
    {
        ScatterMeshHeader *pMesh = static_cast<ScatterMeshHeader *>(pResource);
        if (pMesh->Texture)
        {
            pMesh->Texture->Release();
            pMesh->Texture = 0;
        }
        if (pMesh->NormalMapTexture)
        {
            pMesh->NormalMapTexture->Release();
            pMesh->NormalMapTexture = 0;
        }
        delete pMesh;
        return true;
    }

    // CD2 0x827AB1E0: a mesh file's LOD level ends its name ("_LOD1" to "_LOD4").
    bool cScatterMeshResources::ProcessResource(const RWS::RWSGUID &resource_id)
    {
        const char *type;
        const char *path;
        const void *pData = RWS::CResourceManager::FindById(&resource_id, &type, 0, &path);
        if (pData && strcmp(type, "SCATMESH") == 0)
        {
            char name[_MAX_FNAME];
            _splitpath(path, 0, 0, name, 0);
            _strlwr(name);
            int lod = 0;
            if (strlen(name) > 5 && _strnicmp(name + strlen(name) - 5, "_LOD", 4) == 0)
            {
                lod = name[strlen(name) - 1] - '1';
                if (lod < 0)
                    lod = 0;
                else if (lod > 3)
                    lod = 3;
                name[strlen(name) - 5] = 0;
            }

            std::pair<ScatterMeshMap::iterator, bool> result = ms_MeshMap.insert(
                ScatterMeshMap::value_type(rw::RwHash32String(name, rw::RWHASH32_INIT), ScatterMesh()));
            if (result.second)
            {
                result.first->second.MaskBit = ms_NextMaskBit;
                ms_pMaskBitMesh[ms_NextMaskBit++] = &result.first->second;
                result.first->second.Name[sizeof(result.first->second.Name) - 1] = 0;
                strncpy(result.first->second.Name, name, sizeof(result.first->second.Name) - 1);
            }
            result.first->second.pLOD[lod] = static_cast<const ScatterMeshHeader *>(pData);
            result.first->second.NumLODs = max(result.first->second.NumLODs, static_cast<unsigned int>(lod + 1));
            result.first->second.Next = m_pMeshes;
            m_pMeshes = &result.first->second;
            return true;
        }
        return false;
    }

    // CD2 0x8224C280.
    void cScatterMeshResources::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        bool bNewMesh = false;
        bool bNewMaxDistance = false;
        for (RWS::CAttributeCommandIterator it(attr, RWS::CSystemCommands::pCSystemCommandsClassID); !it.IsFinished(); ++it)
        {
            if (it->GetCommandId() == 0)
            {
                RWS::RWSGUID ResourceId = it->GetAs_RWSGUID();
                if (ProcessResource(ResourceId))
                    bNewMesh = true;
            }
        }
        for (RWS::CAttributeCommandIterator it(attr, "cScatterMeshResources"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Fade_Min_Distance:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                    pMesh->LODMinDistance = it->GetAs_Real();
                break;
            case CMD_Fade_Max_Distance:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                    pMesh->LODMaxDistance = it->GetAs_Real();
                bNewMaxDistance = true;
                break;
            case CMD_Fade_Falloff_Range:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                    pMesh->LODAlphaFalloff = it->GetAs_Real();
                break;
            case CMD_Mesh_LOD_Distance:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                    pMesh->MeshLODRecip = 1.0f / it->GetAs_Real();
                break;
            case CMD_Animation_Type:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                    pMesh->ShaderTypeExtra = (pMesh->ShaderTypeExtra & ~cScatter::ShaderType_Anim_Mask) |
                        (it->GetAs_Int32() << cScatter::ShaderType_Anim_Shift);
                break;
            case CMD_Sound_Name:
                {
                    const char *pSoundName = it->GetAs_char_ptr();
                    if (*pSoundName)
                    {
                        unsigned int nSoundName = Fun_Runtime::HashString(pSoundName);
                        for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                            pMesh->SoundName = nSoundName;
                    }
                }
                break;
            case CMD_Vertex_Lighting:
                for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
                {
                    if (it->GetAs_bool())
                        pMesh->ShaderTypeExtra |= cScatter::ShaderType_VertexLighting;
                    else
                        pMesh->ShaderTypeExtra &= ~cScatter::ShaderType_VertexLighting;
                }
                break;
            }
        }
        for (ScatterMesh *pMesh = m_pMeshes; pMesh; pMesh = pMesh->Next)
            pMesh->LODRecipRange = 1.0f / (pMesh->LODMaxDistance - pMesh->LODMinDistance);
        if (bNewMesh && cScatter::RetInstance())
            cScatter::RetInstance()->LinkMeshes();
        if (bNewMaxDistance)
        {
            ms_LODMaxDistance = 0.0f;
            for (ScatterMeshMap::const_iterator it = ms_MeshMap.begin(); it != ms_MeshMap.end(); ++it)
                ms_LODMaxDistance = Fun_Runtime::fMax(ms_LODMaxDistance, it->second.LODMaxDistance);
        }
    }

    // CD2 0x827AB000: turns the offsets of a file just read into pointers. Not written: rule R4 has no way to write it.
    bool FixupScatter(ScatterHeader *scatter_header);

    // CD2 0x827AB490.
    cScatter::cScatter()
        : m_pScatter(0), m_pScatterUnpackBuffer(0), m_pScatterUnpackPtr(0), m_ScatterUnpackBufferSize(0), m_Frame(1),
          m_Scissor(false), m_ShowBoundBoxes(false), m_UseAlphaToCoverage(true), m_EnableDepthPass(true), m_Enabled(true),
          m_EnableSubSplit(true), m_GrassAnimUScroll(0.00001f), m_GrassAnimVScroll(0.00001f), m_GrassAnimSinSpeed(0.001f),
          m_AlphaBrightness(0.4f), m_NonStreamedDataSize(0)
    {
        ms_pInstance = this;
        m_pSubGroupPredication = new unsigned long[256];
        m_pExportRanges = new ExportBufferRange[512];
        m_pExportRangesEnd = m_pExportRanges + 512;
        InitShaders(false, false);
        s_ScissorCmd.Add(L"scatterscissor", EnableScissor, this, L"Scissor scatter", L"scatter", false, 0);
        s_BoundBoxCmd.Add(L"scatterbox", EnableBoundBoxes, this, L"Show scatter bound boxes", L"scatter", false, 0);
        s_AlphaToCoverageCmd.Add(L"scatteratoc", EnableAlphaToCoverage, this, L"Use alpha to coverage", L"scatter", false,
            0);
        s_DepthPassCmd.Add(L"scatterdepth", EnableDepthPass, this, L"Enable scatter depth pass", L"scatter", false, 0);
        s_EnableCmd.Add(L"scatterenable", EnableScatter, this, L"Enable scatter", L"scatter", false, 0);
        s_SubSplitCmd.Add(L"scattersubsplit", EnableSubSplit, this, L"Enable scatter sub group splitting", L"scatter",
            false, 0);
        s_AlphaBrightnessCmd.Add(L"scatterbright", SetAlphaBrightness, this, L"Set scatter afterlight brightness",
            L"scatter", false, 0);
        m_GrassAnimNoiseScale = 100.0f;
        m_GrassAnimFrequency = XMVectorSet(0.3f, 0.6f, 0.7f, 1.4f) / Pi2;
        m_GrassAnimPhaseScaleX = XMVectorSet(0.01f, 0.02f, 0.03f, 0.04f);
        m_GrassAnimPhaseScaleZ = XMVectorSet(0.05f, 0.06f, 0.07f, 0.08f);
        m_GrassAnimVars.NoiseUVScaleOffset = XMVectorSet(0.001f, 0.001f, 0.0f, 0.0f);
        m_GrassAnimVars.Time = XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);
        m_GrassAnimVars.DirX = XMVectorSet(0.1f, 0.0f, 0.03f, -0.01f);
        m_GrassAnimVars.DirZ = XMVectorSet(0.0f, 0.07f, 0.02f, 0.005f);
        UpdateGrassAnimVars();
        m_pChunkCache = new ChunkCacheEntry[msc_MaxChunks];
        m_pFreeChunks = new ChunkCacheEntry *[msc_MaxChunks];
        for (unsigned int i = 0; i < msc_MaxChunks; ++i)
            m_pFreeChunks[i] = &m_pChunkCache[i];
        m_pFreeChunksPtr = m_pFreeChunks + msc_MaxChunks;
        ms_OutstandingLoadRequests = 0;
    }

    // Forced inline: CD2's deleting destructor (0x827AB8C8) contains this body, and there is no other copy.
    __forceinline cScatter::~cScatter()
    {
        ms_pInstance = 0;
        delete[] m_pSubGroupPredication;
        TermShaders(false);
        delete[] m_pChunkCache;
        delete[] m_pFreeChunks;
    }

    // CD2 0x827AB970.
    void cScatter::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        for (RWS::CAttributeCommandIterator it(attr, "cScatter"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Noise_UScale:
                m_GrassAnimVars.NoiseUVScaleOffset.x = it->GetAs_Real();
                break;
            case CMD_Noise_VScale:
                m_GrassAnimVars.NoiseUVScaleOffset.y = it->GetAs_Real();
                break;
            case CMD_Noise_UScroll:
                m_GrassAnimUScroll = it->GetAs_Real();
                break;
            case CMD_Noise_VScroll:
                m_GrassAnimVScroll = it->GetAs_Real();
                break;
            case CMD_Sin_Frequency_1:
                m_GrassAnimFrequency.x = it->GetAs_Real() / Pi2;
                break;
            case CMD_Sin_Frequency_2:
                m_GrassAnimFrequency.y = it->GetAs_Real() / Pi2;
                break;
            case CMD_Sin_Frequency_3:
                m_GrassAnimFrequency.z = it->GetAs_Real() / Pi2;
                break;
            case CMD_Sin_Frequency_4:
                m_GrassAnimFrequency.w = it->GetAs_Real() / Pi2;
                break;
            case CMD_Sin_DirectionX_1:
                m_GrassAnimVars.DirX.x = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionZ_1:
                m_GrassAnimVars.DirZ.x = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionX_2:
                m_GrassAnimVars.DirX.y = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionZ_2:
                m_GrassAnimVars.DirZ.y = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionX_3:
                m_GrassAnimVars.DirX.z = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionZ_3:
                m_GrassAnimVars.DirZ.z = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionX_4:
                m_GrassAnimVars.DirX.w = it->GetAs_Real();
                break;
            case CMD_Sin_DirectionZ_4:
                m_GrassAnimVars.DirZ.w = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_X_1:
                m_GrassAnimPhaseScaleX.x = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_Z_1:
                m_GrassAnimPhaseScaleZ.x = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_X_2:
                m_GrassAnimPhaseScaleX.y = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_Z_2:
                m_GrassAnimPhaseScaleZ.y = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_X_3:
                m_GrassAnimPhaseScaleX.z = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_Z_3:
                m_GrassAnimPhaseScaleZ.z = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_X_4:
                m_GrassAnimPhaseScaleX.w = it->GetAs_Real();
                break;
            case CMD_Sin_Phase_Scale_Z_4:
                m_GrassAnimPhaseScaleZ.w = it->GetAs_Real();
                break;
            case CMD_Sin_Time_Scale:
                m_GrassAnimSinSpeed = it->GetAs_Real();
                break;
            case CMD_Sin_Noise_Scale:
                m_GrassAnimNoiseScale = it->GetAs_Real();
                break;
            }
        }
        UpdateGrassAnimVars();
    }

    // CD2 0x823AAC60: reads a level's scatter file, whose objects stay on the disc until their chunk is needed.
    ScatterHeader *cScatter::LoadScatter(const char *fname, unsigned int id)
    {
        HANDLE hFile = CreateFile(fname, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (hFile != INVALID_HANDLE_VALUE)
        {
            ScatterHeader Header;
            DWORD nRead;
            if (ReadFile(hFile, &Header, sizeof(Header), &nRead, 0) && nRead == sizeof(Header))
            {
                if (Header.Magic == ScatterHeader::MAGIC)
                {
                    unsigned int nSize = Header.ObjectsOffset;
                    ScatterHeader *pScatter =
                        static_cast<ScatterHeader *>(Fun_Runtime::FunMalloc_Contiguous(nSize, PAGE_READWRITE));
                    if (SetFilePointer(hFile, 0, 0, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
                        ReadFile(hFile, pScatter, nSize, &nRead, 0) && nRead == nSize)
                    {
                        FixupScatter(pScatter);
                        pScatter->Identifier = id;
                        pScatter->CacheInfo = new ScatterCacheInfo(hFile, pScatter->NumChunks, pScatter);
                        pScatter->Next = m_pScatter;
                        m_pScatter = pScatter;
                        LinkMeshes();
                        m_NonStreamedDataSize += nSize;
                        return pScatter;
                    }
                    Fun_Runtime::CheckDiscError(fname);
                    delete pScatter;
                }
            }
            else
                Fun_Runtime::CheckDiscError(fname);
            CloseHandle(hFile);
        }
        else
            Fun_Runtime::CheckDiscError(fname);
        return 0;
    }

    // CD2 0x827AC158.
    void cScatter::UnloadScatter(unsigned int id)
    {
        ScatterHeader *pPrevious = 0;
        ScatterHeader *pNext;
        for (ScatterHeader *pScatter = m_pScatter; pScatter; pScatter = pNext)
        {
            pNext = pScatter->Next;
            if (pScatter->Identifier == id)
            {
                if (pScatter->CacheInfo->OutstandingLoadRequests)
                {
                    for (unsigned int i = 0; i < pScatter->NumChunks; ++i)
                    {
                        ChunkInfo *pInfo = &pScatter->CacheInfo->Info[i];
                        if (pInfo->CacheEntry && pInfo->CacheEntry->Status == ChunkCacheEntry::STATUS_LOADING)
                            pInfo->CancelFlags = 1;
                    }
                    do
                    {
                        Sleep(50);
                    } while (pScatter->CacheInfo->OutstandingLoadRequests);
                }
                m_NonStreamedDataSize -= pScatter->ObjectsOffset;
                delete pScatter->CacheInfo;
                delete pScatter;
                if (pPrevious)
                    pPrevious->Next = pNext;
                else
                    m_pScatter = pNext;
            }
            else
                pPrevious = pScatter;
        }
    }

    // CD2 0x827AC280.
    void cScatter::LinkMeshes()
    {
        for (ScatterHeader *pScatter = m_pScatter; pScatter; pScatter = pScatter->Next)
        {
            for (unsigned int i = 0; i < pScatter->NumGroups; ++i)
            {
                ScatterGroup *pGroup = &pScatter->Groups[i];
                if (!pGroup->Linked)
                {
                    const ScatterMesh *pMesh = cScatterMeshResources::GetMesh(pGroup->MeshName);
                    if (pMesh)
                    {
                        pGroup->Mesh = pMesh;
                        pGroup->Linked = 1;
                    }
                }
            }
        }
    }

    // CD2 0x827AC388.
    void cScatter::InitShaders(bool reload, bool revert)
    {
        D3DDevice *pDevice = g_Display.GetDevice();
        for (unsigned int i = 0; i < Num_ShaderTypes; ++i)
        {
            if ((i & (ShaderType_NormalMap | ShaderType_VertexLighting)) == (ShaderType_NormalMap | ShaderType_VertexLighting))
                continue;

            const char *szAnim;
            switch ((i & ShaderType_Anim_Mask) >> ShaderType_Anim_Shift)
            {
            case ShaderAnimType_Grass:
                szAnim = "GRASS_ANIM";
                break;
            default:
                szAnim = "";
                break;
            }

            char szPSDefines[256];
            char szVSDefines[256];
            const char *szPSEntry;
            const char *szVSEntry;
            if (i & ShaderType_NormalDepth)
            {
                sprintf_s(szPSDefines, "%s;%s", i & ShaderType_DoubleSided ? "DOUBLE_SIDED" : "",
                    i & ShaderType_AlphaTest ? "ALPHA_TEST" : "");
                sprintf_s(szVSDefines, "%s;%s", i & ShaderType_AlphaTest ? "ALPHA_TEST" : "", szAnim);
                szPSEntry = "psScatterNormalDepth";
                szVSEntry = "vsScatterNormalDepth";
            }
            else
            {
                sprintf_s(szPSDefines, "ENABLE_SHADOWS;%s;%s;%s;%s;%s", i & ShaderType_NormalMap ? "ENABLE_NORMAL_MAP" : "",
                    i & ShaderType_DoubleSided ? "DOUBLE_SIDED" : "", i & ShaderType_AlphaTest ? "ALPHA_TEST" : "",
                    i & ShaderType_Interior ? "INTERIOR_LIGHTING" : "",
                    i & ShaderType_VertexLighting ? "VERTEX_LIGHTING" : "");
                sprintf_s(szVSDefines, "%s;%s;%s;%s", i & ShaderType_NormalMap ? "ENABLE_NORMAL_MAP" : "",
                    i & ShaderType_VertexLighting ? "VERTEX_LIGHTING" : "",
                    (i & (ShaderType_DoubleSided | ShaderType_VertexLighting)) ==
                        (ShaderType_DoubleSided | ShaderType_VertexLighting) ? "DOUBLE_SIDED" : "",
                    szAnim);
                szPSEntry = "psScatter";
                szVSEntry = "vsScatter";
            }

            D3DXMACRO aVSMacros[16];
            D3DXMACRO aPSMacros[256];       // CD2's frame has room for 256, though both calls below pass 15
            aVSMacros[0].Name = "COMPILE_VS";
            aVSMacros[0].Definition = 0;
            aPSMacros[0].Name = "COMPILE_PS";
            aPSMacros[0].Definition = 0;
            cShader::ParseDefines(szVSDefines, &aVSMacros[1], 15);
            cShader::ParseDefines(szPSDefines, &aPSMacros[1], 15);
            CreateVFXVertexShader(pDevice, "d:\\vfx\\shader_scatter.fx", aVSMacros, szVSEntry, 0, &m_pScatterVertexShader[i],
                0, !reload || revert);
            CreateVFXPixelShader(pDevice, "d:\\vfx\\shader_scatter.fx", aPSMacros, szPSEntry, 0, &m_pScatterPixelShader[i],
                0, !reload || revert);
        }

        if (!reload)
        {
            m_pScatterUnpackShader = new cShader_Scatter_Unpack;
            m_pScatterUnpackIndexedShader = new cShader_Scatter_Unpack_Indexed;
            m_pScatterVertexDecl[0] = CreateRopeVertexDecl(sc_ScatterVertexElements);
            m_pScatterVertexDecl[1] = CreateRopeVertexDecl(sc_ScatterNormalMapVertexElements);
            m_pScatterUnpackVertexDecl = CreateRopeVertexDecl(sc_ScatterUnpackElements);
            LoadVFXTexture(pDevice, "Textures\\grassanim.dds", &m_pGrassAnimTexture);
            m_pObjectChunkBuffer = Fun_Runtime::FunMalloc_Contiguous(0x200000, PAGE_READWRITE);
            XGSetVertexBufferHeader(0x200000, 0, 0, 0, &m_ObjectVertexBuffer);
            XGOffsetResourceAddress(&m_ObjectVertexBuffer, m_pObjectChunkBuffer);
        }
    }

    // CD2 0x827AC7F0.
    void cScatter::TermShaders(bool reload)
    {
        for (int i = 0; i < Num_ShaderTypes; ++i)
        {
            if (m_pScatterVertexShader[i])
            {
                m_pScatterVertexShader[i]->Release();
                m_pScatterVertexShader[i] = 0;
            }
            if (m_pScatterPixelShader[i])
            {
                m_pScatterPixelShader[i]->Release();
                m_pScatterPixelShader[i] = 0;
            }
        }
        if (!reload)
        {
            for (int i = 0; i < Num_ShaderDeclTypes; ++i)
            {
                if (m_pScatterVertexDecl[i])
                {
                    m_pScatterVertexDecl[i]->Release();
                    m_pScatterVertexDecl[i] = 0;
                }
            }
            delete m_pScatterUnpackShader;
            delete m_pScatterUnpackIndexedShader;
            if (m_pScatterUnpackVertexDecl)
            {
                m_pScatterUnpackVertexDecl->Release();
                m_pScatterUnpackVertexDecl = 0;
            }
            if (m_pGrassAnimTexture)
            {
                m_pGrassAnimTexture->Release();
                m_pGrassAnimTexture = 0;
            }
            delete m_pObjectChunkBuffer;
        }
    }

    // CD2 0x827ACD80: the nearer of two equally visible chunks first.
    bool cScatter::CompareChunkVisibility(const ChunkInfo *chunk_a, const ChunkInfo *chunk_b)
    {
        if (chunk_b->Visible < chunk_a->Visible)
            return true;
        if (chunk_b->Visible == chunk_a->Visible)
            return chunk_a->Distance < chunk_b->Distance;
        return false;
    }

    // CD2 0x827ACDC8.
    bool cScatter::CompareEvictionCandidates(const ChunkCacheEntry *chunk_a, const ChunkCacheEntry *chunk_b)
    {
        if (chunk_a->LastUse < chunk_b->LastUse)
            return true;
        if (chunk_a->LastUse == chunk_b->LastUse)
        {
            if (chunk_a->Info->Visible < chunk_b->Info->Visible)
                return true;
            if (chunk_a->Info->Visible == chunk_b->Info->Visible && chunk_a->Info->Distance > chunk_b->Info->Distance)
                return true;
        }
        return false;
    }

    // CD2 0x827AEAB0.
    void cScatter::Synchronise()
    {
        float fDeltaTime = (float)RWS::Time::RetDeltaTime();
        m_GrassAnimVars.NoiseUVScaleOffset.z =
            fmodf(m_GrassAnimUScroll * fDeltaTime + m_GrassAnimVars.NoiseUVScaleOffset.z, 1.0f);
        m_GrassAnimVars.NoiseUVScaleOffset.w =
            fmodf(m_GrassAnimVScroll * fDeltaTime + m_GrassAnimVars.NoiseUVScaleOffset.w, 1.0f);
        float fSinTime = m_GrassAnimSinSpeed * fDeltaTime;
        m_GrassAnimVars.Time.x = fmodf(m_GrassAnimFrequency.x * fSinTime + m_GrassAnimVars.Time.x, 1.0f);
        m_GrassAnimVars.Time.y = fmodf(m_GrassAnimFrequency.y * fSinTime + m_GrassAnimVars.Time.y, 1.0f);
        m_GrassAnimVars.Time.z = fmodf(m_GrassAnimFrequency.z * fSinTime + m_GrassAnimVars.Time.z, 1.0f);
        m_GrassAnimVars.Time.w = fmodf(m_GrassAnimFrequency.w * fSinTime + m_GrassAnimVars.Time.w, 1.0f);
        ++m_Frame;
    }

    // CD2 0x827AEC00.
    void cScatter::LevelLoaded(const wchar_t *name)
    {
        unsigned int nName = Fun_Runtime::HashString(name);
        char szSearch[MAX_PATH];
        sprintf_s(szSearch, "%S.scat", name);
        for (unsigned int i = 0; i < RetDataFileCount(); ++i)
        {
            const char *szPath = RetDataFileList()[i];
            char szPattern[MAX_PATH];
            sprintf_s(szPattern, "%s%s", szPath, szSearch);
            WIN32_FIND_DATA FindData;
            HANDLE hFind = FindFirstFile(szPattern, &FindData);
            if (hFind != INVALID_HANDLE_VALUE)
            {
                do
                {
                    char szFileName[MAX_PATH];
                    sprintf_s(szFileName, "%s%s", szPath, FindData.cFileName);
                    LoadScatter(szFileName, nName);
                } while (FindNextFile(hFind, &FindData));
                CloseHandle(hFind);
            }
        }
    }

    // CD2 0x827AED10.
    void cScatter::ReloadShaders(bool revert)
    {
        if (!g_szShaderReloadFilter || !_stricmp(g_szShaderReloadFilter, "scatter"))
        {
            TermShaders(true);
            InitShaders(true, revert);
        }
    }

    // CD2 0x827AEE68.
    void cScatter::EnableScissor(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_Scissor = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEEA8.
    void cScatter::EnableBoundBoxes(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_ShowBoundBoxes = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEEE8.
    void cScatter::EnableAlphaToCoverage(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_UseAlphaToCoverage = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEF28.
    void cScatter::EnableDepthPass(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_EnableDepthPass = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEF68.
    void cScatter::EnableScatter(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_Enabled = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEFA8.
    void cScatter::EnableSubSplit(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_EnableSubSplit = _wtoi(sArgs) != 0;
    }

    // CD2 0x827AEFE8.
    void cScatter::SetAlphaBrightness(void *pObjectUntyped, wchar_t *sArgs)
    {
        static_cast<cScatter *>(pObjectUntyped)->m_AlphaBrightness = (float)_wtof(sArgs);
    }
}
