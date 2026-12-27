// src/VFX/ParticleSystem/cParticleEffectManager.cpp
//
// Class: cParticleEffectManager (namespace: VFX). Set up automatically. The address range
// and the evidence for it are in config/splits.txt; RuffKing's object for it is cParticleEffectManager.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/ParticleSystem/cParticleEffectManager.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/ParticleSystem/cParticleEffectManager.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "rws/logic.h"
#include "VFX/cParticleEffectManager.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cParticleShaders.h"

D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

namespace VFX
{
    cShader *cParticleEffectManager::ms_pAnyBonesSkinOverlayShader[32];
    cShader *cParticleEffectManager::ms_pSkinOverlayShader[32];
    cShader *cParticleEffectManager::ms_pTrailShader[8];
    cShader *cParticleEffectManager::ms_pMeshShader[16];
    cShader *cParticleEffectManager::ms_pParticleShader[256];
    cShader *cParticleEffectManager::ms_pLightningShader;
    cShader *cParticleEffectManager::ms_pBlitDepthShader;
    cShader *cParticleEffectManager::ms_pTorusDistortShader;
    cShader *cParticleEffectManager::ms_pBlitParticlesShader;
    D3DVertexDeclaration *cParticleEffectManager::ms_pParticleVertexDecl;
    D3DVertexDeclaration *cParticleEffectManager::ms_pMeshVertexDecl;
    D3DVertexDeclaration *cParticleEffectManager::ms_pMeshParticleVertexDecl;
    D3DVertexDeclaration *cParticleEffectManager::ms_pParticleTrailVertexDecl;
    D3DVertexDeclaration *cParticleEffectManager::ms_pTrailVertexDecl;
    D3DVertexDeclaration *cParticleEffectManager::ms_pLightningVertexDecl;
    cParticleEffectManager::cTextureMap cParticleEffectManager::ms_TextureMap;

    // CD2 0x822B9328.
    void cParticleEffectManager::InitShaders()
    {
        if (ms_pParticleShader[0])
            return;
        ms_pParticleShader[0] = new cShader_Particles;
        ms_pParticleShader[BLEND_FRAMES] = new cShader_Particles_BlendFrames;
        ms_pParticleShader[LIGHTING] = new cShader_Particles_Lighting;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING] = new cShader_Particles_Lighting_BlendFrames;
        ms_pParticleShader[LIGHTING | NORMAL_MAP] = new cShader_Particles_NormalMap_TSLighting_0;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_0_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_1] = new cShader_Particles_NormalMap_TSLighting_1;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_1_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_2] = new cShader_Particles_NormalMap_TSLighting_2;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_2_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_N] = new cShader_Particles_NormalMap_Lighting_N;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_Lighting_N_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_0;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_0_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_1] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_1;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_1_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_2] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_2;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_2_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_N] =
            new cShader_Particles_NormalMap_Lighting_BlendFrames_N;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_Lighting_BlendFrames_N_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_1] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_1 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_2] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_2 | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_N] =
            new cShader_Particles_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_N | NON_SCREEN_ALIGNED] =
            new cShader_Particles_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N_NonScreenAligned;
        ms_pParticleShader[DISTORT] = new cShader_Particles_Distort;
        ms_pParticleShader[DISTORT | NON_SCREEN_ALIGNED] = new cShader_Particles_Distort_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | DISTORT] = new cShader_Particles_Distort_BlendFrames;
        ms_pParticleShader[BLEND_FRAMES | DISTORT | NON_SCREEN_ALIGNED] =
            new cShader_Particles_Distort_BlendFrames_NonScreenAligned;
        ms_pParticleShader[SOFT_CLIP] = new cShader_Particles_SoftClip;
        ms_pParticleShader[BLEND_FRAMES | SOFT_CLIP] = new cShader_Particles_SoftClip_BlendFrames;
        ms_pParticleShader[LIGHTING | SOFT_CLIP] = new cShader_Particles_SoftClip_Lighting;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | SOFT_CLIP] = new cShader_Particles_SoftClip_Lighting_BlendFrames;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | SOFT_CLIP] = new cShader_Particles_SoftClip_NormalMap_TSLighting_0;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_0_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_1;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_1_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_2;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_2_NonScreenAligned;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_N;
        ms_pParticleShader[LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_N_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_0;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_0_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_1;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_1 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_1_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_2;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_2 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_2_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_BlendFrames_N;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | POINT_LIGHTS_N | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_BlendFrames_N_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_1 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_1 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_2 | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_2 | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_N | SOFT_CLIP] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N;
        ms_pParticleShader[BLEND_FRAMES | LIGHTING | NORMAL_MAP | DONT_BLEND_NORMAL_MAP_FRAMES | POINT_LIGHTS_N | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N_NonScreenAligned;
        ms_pParticleShader[DISTORT | SOFT_CLIP] = new cShader_Particles_SoftClip_Distort;
        ms_pParticleShader[DISTORT | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_Distort_NonScreenAligned;
        ms_pParticleShader[BLEND_FRAMES | DISTORT | SOFT_CLIP] = new cShader_Particles_SoftClip_Distort_BlendFrames;
        ms_pParticleShader[BLEND_FRAMES | DISTORT | SOFT_CLIP | NON_SCREEN_ALIGNED] =
            new cShader_Particles_SoftClip_Distort_BlendFrames_NonScreenAligned;
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 8, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
                { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1 },
                { 0, 16, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 32, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
                D3DDECL_END()
            };
            ms_pParticleVertexDecl = CreateRopeVertexDecl(elements);
        }
        ms_pMeshShader[0] = new cShader_Mesh;
        ms_pMeshShader[MESH_LIGHTING] = new cShader_Mesh_Lighting;
        ms_pMeshShader[MESH_PARTICLES] = new cShader_Mesh_Particles;
        ms_pMeshShader[MESH_LIGHTING | MESH_PARTICLES] = new cShader_Mesh_Particles_Lighting;
        ms_pMeshShader[MESH_BLEND_FRAMES] = new cShader_Mesh_BlendFrames;
        ms_pMeshShader[MESH_LIGHTING | MESH_BLEND_FRAMES] = new cShader_Mesh_Lighting_BlendFrames;
        ms_pMeshShader[MESH_PARTICLES | MESH_BLEND_FRAMES] = new cShader_Mesh_Particles_BlendFrames;
        ms_pMeshShader[MESH_LIGHTING | MESH_PARTICLES | MESH_BLEND_FRAMES] =
            new cShader_Mesh_Particles_Lighting_BlendFrames;
        ms_pMeshShader[MESH_DISTORT] = new cShader_Mesh_Distort;
        ms_pMeshShader[MESH_PARTICLES | MESH_DISTORT] = new cShader_Mesh_Distort_Particles;
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 12, D3DDECLTYPE_DEC3N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
                { 0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
                D3DDECL_END()
            };
            ms_pMeshVertexDecl = CreateRopeVertexDecl(elements);
        }
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 8, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
                { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1 },
                { 0, 16, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 32, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
                { 1, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 2 },
                { 1, 12, D3DDECLTYPE_DEC3N, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 2 },
                { 1, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2 },
                { 1, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 2 },
                D3DDECL_END()
            };
            ms_pMeshParticleVertexDecl = CreateRopeVertexDecl(elements);
        }
        ms_pTrailShader[PARTICLE_TRAIL] = new cShader_ParticleTrail;
        ms_pTrailShader[PARTICLE_TRAIL | TRAIL_DISTORT] = new cShader_ParticleTrail_Distort;
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 12, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                { 0, 16, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
                { 0, 28, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2 },
                D3DDECL_END()
            };
            ms_pParticleTrailVertexDecl = CreateRopeVertexDecl(elements);
        }
        ms_pTrailShader[TRAIL] = new cShader_Trail;
        ms_pTrailShader[TRAIL | TRAIL_DISTORT] = new cShader_Trail_Distort;
        ms_pTrailShader[MULTI_TRAIL] = new cShader_MultiTrail;
        ms_pTrailShader[MULTI_TRAIL | TRAIL_DISTORT] = new cShader_MultiTrail_Distort;
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
                D3DDECL_END()
            };
            ms_pTrailVertexDecl = CreateRopeVertexDecl(elements);
        }
        ms_pLightningShader = new cShader_Lightning;
        {
            const D3DVERTEXELEMENT9 elements[] =
            {
                { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
                { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 1 },
                { 0, 24, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 2 },
                { 0, 36, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 3 },
                { 0, 48, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
                D3DDECL_END()
            };
            ms_pLightningVertexDecl = CreateRopeVertexDecl(elements);
        }
        ms_pSkinOverlayShader[0] = new cShader_Skin_Overlay_1;
        ms_pSkinOverlayShader[1] = new cShader_Skin_Overlay_2;
        ms_pSkinOverlayShader[2] = new cShader_Skin_Overlay_3;
        ms_pSkinOverlayShader[3] = new cShader_Skin_Overlay_4;
        ms_pSkinOverlayShader[SKIN_BLEND_FRAMES] = new cShader_Skin_Overlay_BlendFrames_1;
        ms_pSkinOverlayShader[1 | SKIN_BLEND_FRAMES] = new cShader_Skin_Overlay_BlendFrames_2;
        ms_pSkinOverlayShader[2 | SKIN_BLEND_FRAMES] = new cShader_Skin_Overlay_BlendFrames_3;
        ms_pSkinOverlayShader[3 | SKIN_BLEND_FRAMES] = new cShader_Skin_Overlay_BlendFrames_4;
        ms_pSkinOverlayShader[SKIN_DISTORT] = new cShader_Skin_Overlay_Distort_1;
        ms_pSkinOverlayShader[1 | SKIN_DISTORT] = new cShader_Skin_Overlay_Distort_2;
        ms_pSkinOverlayShader[2 | SKIN_DISTORT] = new cShader_Skin_Overlay_Distort_3;
        ms_pSkinOverlayShader[3 | SKIN_DISTORT] = new cShader_Skin_Overlay_Distort_4;
        ms_pSkinOverlayShader[SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] = new cShader_Skin_Overlay_Distort_NormalMap_1;
        ms_pSkinOverlayShader[1 | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_2;
        ms_pSkinOverlayShader[2 | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_3;
        ms_pSkinOverlayShader[3 | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_4;
        ms_pSkinOverlayShader[SKIN_BLEND_FRAMES | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_BlendFrames_1;
        ms_pSkinOverlayShader[1 | SKIN_BLEND_FRAMES | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_BlendFrames_2;
        ms_pSkinOverlayShader[2 | SKIN_BLEND_FRAMES | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_BlendFrames_3;
        ms_pSkinOverlayShader[3 | SKIN_BLEND_FRAMES | SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
            new cShader_Skin_Overlay_Distort_NormalMap_BlendFrames_4;
        ms_pTorusDistortShader = new cShader_TorusDistort;
        ms_pBlitDepthShader = new cShader_BlitDepthShader;
        ms_pBlitParticlesShader = new cShader_BlitParticlesShader;
        InitSkinOverlayShaders();
    }

    // CD2 0x827EB598.
    void cParticleEffectManager::InitSkinOverlayShaders()
    {
        if (!ms_pAnyBonesSkinOverlayShader[0])
        {
            ms_pAnyBonesSkinOverlayShader[0] = cShader_Skin_Overlay::Create();
            ms_pAnyBonesSkinOverlayShader[SKIN_BLEND_FRAMES] = cShader_Skin_Overlay_BlendFrames::Create();
            ms_pAnyBonesSkinOverlayShader[SKIN_DISTORT] = cShader_Skin_Overlay_Distort::Create();
            ms_pAnyBonesSkinOverlayShader[SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP] =
                cShader_Skin_Overlay_Distort_NormalMap::Create();
            ms_pAnyBonesSkinOverlayShader[SKIN_DISTORT | SKIN_DISTORT_NORMAL_MAP | SKIN_BLEND_FRAMES] =
                cShader_Skin_Overlay_Distort_NormalMap_BlendFrames::Create();
        }
    }

    // CD2 0x822BA670.
    bool cParticleEffectManager::TerminateLowestPriorityInstance(float fBelowPriority)
    {
        float fLowestPriority = fBelowPriority;
        cParticleEffectInstance *pLowest = 0;
        for (cParticleEffectInstance **ppInstance = m_aEffectInstances; ppInstance < m_pNextFreeEffectInstance; ++ppInstance)
        {
            cParticleEffectInstance *pInstance = *ppInstance;
            if (!pInstance->IsTerminated() && pInstance->GetPriority() < fLowestPriority)
            {
                pLowest = pInstance;
                fLowestPriority = pInstance->GetPriority();
            }
        }
        if (pLowest)
        {
            TerminateParticleEffect(pLowest);
            return true;
        }
        return false;
    }

    const Fun_Runtime::cClass &cParticleEffectManager::RetClass() const
    {
        return *ms_pcParticleEffectManagerClass;
    }

    bool cParticleEffectManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcParticleEffectManagerClass->IsA(c);
    }

    const char *cParticleEffectManager::RetClassName() const
    {
        return "cParticleEffectManager";
    }

    // inline: CD2 expands both in the destructor and keeps no copy of either.
    inline void cParticleEffectManager::FlushTextures()
    {
        for (cTextureMap::iterator it = ms_TextureMap.begin(); it != ms_TextureMap.end(); ++it)
            it->second->Release();
        ms_TextureMap.clear();
    }

    inline void cParticleEffectManager::TermDownsampleBuffers()
    {
        for (int i = 0; i < 5; ++i)
        {
            m_pDownsampleBufferRT[i]->Release();
            m_pDownsampleBufferDS[i]->Release();
        }
    }

    // CD2 0x827EA450.
    cParticleEffectManager::~cParticleEffectManager()
    {
        for (cParticleEffectInstance **ppInstance = m_aEffectInstances; ppInstance < m_pNextFreeEffectInstance; ++ppInstance)
        {
            if (*ppInstance)
                (*ppInstance)->Destroy();
        }
        if (m_aEffectInstances)
        {
            delete[] m_aEffectInstances;
            m_aEffectInstances = 0;
        }
        for (cParticleEffectInstance **ppInstance = m_aNewEffectInstances; ppInstance < m_pNextNewEffectInstance; ++ppInstance)
        {
            if (*ppInstance)
                (*ppInstance)->Destroy();
        }
        if (m_aNewEffectInstances)
        {
            delete[] m_aNewEffectInstances;
            m_aNewEffectInstances = 0;
        }
        if (m_aInstancePreRenderOrder)
        {
            delete[] m_aInstancePreRenderOrder;
            m_aInstancePreRenderOrder = 0;
        }
        if (m_aInstanceRenderOrder)
        {
            delete[] m_aInstanceRenderOrder;
            m_aInstanceRenderOrder = 0;
        }
        if (m_aInstancePostRenderOrder)
        {
            delete[] m_aInstancePostRenderOrder;
            m_aInstancePostRenderOrder = 0;
        }
        FlushTextures();
        FreeParticleBuffer();
        TermDownsampleBuffers();
        while (m_pFreeFences)
        {
            ParticleBufferFence *pFence = m_pFreeFences;
            m_pFreeFences = pFence->Next;
            delete pFence;
        }
        UnLinkMsg(RWS::iMsgRunningPostTick);
        if (m_pScreenTexture)
            m_pScreenTexture->Release();
        g_pParticleEffectManager = 0;
    }

    // CD2 0x827EA6E0: the resource takes the first free index, or the index its name already has.
    int cParticleEffectManager::RegisterParticleEffectResource(const char *name, cParticleEffectResource *resource)
    {
        cParticleEffectManager *pManager = g_pParticleEffectManager;
        unsigned int nID = 0;
        while (nID < pManager->m_vEffectResources.size() && pManager->m_vEffectResources[nID])
            ++nID;
        std::pair<cEffectResourceMap::iterator, bool> result =
            pManager->m_EffectResourceMap.insert(std::make_pair(name, nID));
        if (!result.second)
        {
            pManager->m_vEffectResources[result.first->second] = resource;
            nID = result.first->second;
        }
        else if (nID == pManager->m_vEffectResources.size())
            pManager->m_vEffectResources.push_back(resource);
        else
            pManager->m_vEffectResources[nID] = resource;
        resource->SetID(nID);
        return nID;
    }

    // CD2 0x827EA810.
    void cParticleEffectManager::UnregisterParticleEffectResource(const char *name)
    {
        cParticleEffectManager *pManager = g_pParticleEffectManager;
        int nID = pManager->RetEffectId(name);
        if (nID != -1)
        {
            pManager->m_vEffectResources[nID]->Release();
            pManager->m_vEffectResources[nID] = 0;
            pManager->m_EffectResourceMap.erase(name);
        }
    }

    // CD2 0x827EB5F8. RuffKing's body on CD2's static method; CreateInstance, FadeIn and the counters' accessors are
    // expanded in it.
    bool cParticleEffectManager::SpawnParticleEffect(int nEffectId, const Fun_Runtime::Mtx *pWorldMatrix,
        ParticleEffectParentPtr *pParent, cParticleEffectInstance **ppInstance, float fPriority, bool bUsePriority,
        float fFadeInTime)
    {
        cParticleEffectManager *pManager = g_pParticleEffectManager;
        if (!pManager->m_EffectSpawnEnabled || nEffectId == -1)
            return false;
        bool bCanSpawn = true;
        cParticleEffectResource *pResource = pManager->m_vEffectResources[nEffectId];
        unsigned int nMaxParticles = pResource->GetMaxParticles();
        while (pManager->GetNumActiveInstances() >= pManager->m_nMaxInstances
            || pManager->m_nMaxParticles - pManager->m_nAllocatedParticles < nMaxParticles
            || pManager->m_NumTerminatedNodeBlocks - pManager->m_NumReservedNodeBlocks + pManager->m_NumFreeNodeBlocks
                < pResource->GetNumNodeBlocks())
        {
            if (!bUsePriority || !pManager->TerminateLowestPriorityInstance(fPriority))
            {
                bCanSpawn = false;
                break;
            }
        }
        if (bCanSpawn)
        {
            cParticleEffectInstance *pInstance = pResource->CreateInstance(pWorldMatrix, fPriority, pParent);
            if (pInstance)
            {
                pManager->m_nAllocatedParticles += nMaxParticles;
                *pManager->m_pNextNewEffectInstance = pInstance;
                ++pManager->m_pNextNewEffectInstance;
                if (ppInstance)
                {
                    pInstance->AddRef();
                    *ppInstance = pInstance;
                }
                else if (pParent)
                    pInstance->SetAsOrphan();
                if (fFadeInTime > 0.0f)
                    pInstance->FadeIn(fFadeInTime);
                return true;
            }
        }
        if (ppInstance)
            *ppInstance = 0;
        return false;
    }

    // CD2 0x827EB880.
    int cParticleEffectManager::RetEffectId(const char *szEffectName)
    {
        cEffectResourceMap::iterator it = m_EffectResourceMap.find(szEffectName);
        if (it != m_EffectResourceMap.end())
            return it->second;
        return -1;
    }

    // CD2 0x827EB918.
    cParticleEffectManager *cParticleEffectManager::TerminateParticleEffect(cParticleEffectInstance *instance)
    {
        if (!instance->IsTerminated())
        {
            instance->Terminate();
            m_nAllocatedParticles -= instance->GetResource()->GetMaxParticles();
            ++m_nTerminatedInstances;
            if (!instance->NeedNodeAlloc())
                m_NumTerminatedNodeBlocks += instance->GetResource()->GetNumNodeBlocks();
        }
        return this;
    }

    const Fun_Runtime::cClass *cParticleEffectManager::ms_pcParticleEffectManagerClass = &cParticleEffectManager::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cParticleEffectManagercNonGameBaseInheritRegistrar(
        cParticleEffectManager::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cParticleEffectManagerRegistrar(
        "cParticleEffectManager", cParticleEffectManager::MakeNew, 0x370, false);

    // CD2 0x827DEDB0: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cParticleEffectManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cParticleEffectManager;
    }

    Fun_Runtime::cClass &cParticleEffectManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cParticleEffectManagerClass = new Fun_Runtime::cClass(0x1267, "cParticleEffectManager", 0x370);
        return *cParticleEffectManagerClass;
    }
}
