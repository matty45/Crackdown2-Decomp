// The shaders of VFX::cParticleEffectManager. The names are RuffKing's (its cParticleEffectManager.obj has a traits class for
// every one, with the same file, entry points and defines); the strings are CD2's, from the constructors InitShaders
// (0x822B9328) calls, in the order it calls them.
#ifndef VFX_CPARTICLESHADERS_H
#define VFX_CPARTICLESHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(Particles, "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "")
    DEFINE_SHADER(Particles_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "BLEND_FRAMES")
    DEFINE_SHADER(Particles_Lighting, "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "LIGHTING")
    DEFINE_SHADER(Particles_Lighting_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "BLEND_FRAMES;LIGHTING")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_Lighting_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "NORMAL_MAPPING;LIGHTING")
    DEFINE_SHADER(Particles_NormalMap_Lighting_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "NORMAL_MAPPING;LIGHTING;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_Lighting_BlendFrames_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING")
    DEFINE_SHADER(Particles_NormalMap_Lighting_BlendFrames_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2")
    DEFINE_SHADER(Particles_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING")
    DEFINE_SHADER(Particles_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_Distort,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "DISTORT_MAPPING")
    DEFINE_SHADER(Particles_Distort_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "DISTORT_MAPPING;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_Distort_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "DISTORT_MAPPING;BLEND_FRAMES")
    DEFINE_SHADER(Particles_Distort_BlendFrames_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "DISTORT_MAPPING;BLEND_FRAMES;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip, "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", ";SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "BLEND_FRAMES;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_Lighting,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "LIGHTING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_Lighting_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "BLEND_FRAMES;LIGHTING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "NORMAL_MAPPING;LIGHTING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "NORMAL_MAPPING;LIGHTING;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_BlendFrames_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_BlendFrames_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;NORMAL_MAPPING;LIGHTING;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_0_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=0;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_1_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=1;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_TSLighting_BlendFrames_DontBlendNormalMapFrames_2_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;TANGENT_SPACE_LIGHTING;NUM_POINT_LIGHTS=2;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_NormalMap_Lighting_BlendFrames_DontBlendNormalMapFrames_N_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "BLEND_FRAMES;DONT_BLEND_NORMAL_MAP_FRAMES;NORMAL_MAPPING;LIGHTING;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_Distort,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "DISTORT_MAPPING;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_Distort_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "DISTORT_MAPPING;SOFT_CLIP;NON_SCREEN_ALIGNED")
    DEFINE_SHADER(Particles_SoftClip_Distort_BlendFrames,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles", "DISTORT_MAPPING;BLEND_FRAMES;SOFT_CLIP")
    DEFINE_SHADER(Particles_SoftClip_Distort_BlendFrames_NonScreenAligned,
        "d:\\vfx\\shader_particles_gpu.fx", "vsParticles", "psParticles",
        "DISTORT_MAPPING;BLEND_FRAMES;SOFT_CLIP;NON_SCREEN_ALIGNED")

    DEFINE_SHADER(Mesh, "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "")
    DEFINE_SHADER(Mesh_Lighting, "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "LIGHTING")
    DEFINE_SHADER(Mesh_Particles, "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "PARTICLES")
    DEFINE_SHADER(Mesh_Particles_Lighting,
        "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "PARTICLES;LIGHTING")
    DEFINE_SHADER(Mesh_BlendFrames, "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "BLEND_FRAMES")
    DEFINE_SHADER(Mesh_Lighting_BlendFrames,
        "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "LIGHTING;BLEND_FRAMES")
    DEFINE_SHADER(Mesh_Particles_BlendFrames,
        "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "PARTICLES;BLEND_FRAMES")
    DEFINE_SHADER(Mesh_Particles_Lighting_BlendFrames,
        "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "PARTICLES;LIGHTING;BLEND_FRAMES")
    DEFINE_SHADER(Mesh_Distort, "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "DISTORT_MAPPING")
    DEFINE_SHADER(Mesh_Distort_Particles,
        "d:\\vfx\\shader_particles_mesh.fx", "vsMesh", "psMesh", "DISTORT_MAPPING;PARTICLES")

    DEFINE_SHADER(ParticleTrail, "d:\\vfx\\shader_particles_trails.fx", "vsParticleTrails", "psTrails", "")
    DEFINE_SHADER(ParticleTrail_Distort,
        "d:\\vfx\\shader_particles_trails.fx", "vsParticleTrails", "psTrails", "DISTORT_MAPPING")
    DEFINE_SHADER(Trail, "d:\\vfx\\shader_particles_trails.fx", "vsTrails", "psTrails", "")
    DEFINE_SHADER(Trail_Distort, "d:\\vfx\\shader_particles_trails.fx", "vsTrails", "psTrails", "DISTORT_MAPPING")
    DEFINE_SHADER(MultiTrail, "d:\\vfx\\shader_particles_trails.fx", "vsMultiTrails", "psTrails", "")
    DEFINE_SHADER(MultiTrail_Distort,
        "d:\\vfx\\shader_particles_trails.fx", "vsMultiTrails", "psTrails", "DISTORT_MAPPING")

    DEFINE_SHADER(Lightning, "d:\\vfx\\shader_particles_lightning.fx", "vsLightning", "psLightning", 0)

    DEFINE_SHADER(Skin_Overlay_1,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=1")
    DEFINE_SHADER(Skin_Overlay_2,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=2")
    DEFINE_SHADER(Skin_Overlay_3,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=3")
    DEFINE_SHADER(Skin_Overlay_4,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=4")
    DEFINE_SHADER(Skin_Overlay_BlendFrames_1,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=1;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_BlendFrames_2,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=2;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_BlendFrames_3,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=3;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_BlendFrames_4,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=4;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_Distort_1,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=1;DISTORT_MAPPING")
    DEFINE_SHADER(Skin_Overlay_Distort_2,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=2;DISTORT_MAPPING")
    DEFINE_SHADER(Skin_Overlay_Distort_3,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=3;DISTORT_MAPPING")
    DEFINE_SHADER(Skin_Overlay_Distort_4,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=4;DISTORT_MAPPING")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_1,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=1;DISTORT_MAPPING;DISTORT_NORMAL_MAP")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_2,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=2;DISTORT_MAPPING;DISTORT_NORMAL_MAP")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_3,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=3;DISTORT_MAPPING;DISTORT_NORMAL_MAP")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_4,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=4;DISTORT_MAPPING;DISTORT_NORMAL_MAP")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_BlendFrames_1,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=1;DISTORT_MAPPING;DISTORT_NORMAL_MAP;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_BlendFrames_2,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=2;DISTORT_MAPPING;DISTORT_NORMAL_MAP;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_BlendFrames_3,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=3;DISTORT_MAPPING;DISTORT_NORMAL_MAP;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_BlendFrames_4,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=4;DISTORT_MAPPING;DISTORT_NORMAL_MAP;BLEND_FRAMES")

    DEFINE_SHADER(TorusDistort,
        "d:\\vfx\\shader_particles_torus_distort.fx", "vsTorusDistort", "psTorusDistort", "REVERSED_Z")

    DEFINE_SHADER(BlitDepthShader, "d:\\VFX\\shader_particle_helper.fx", "vsBlit", "psBlitDepth", 0)
    DEFINE_SHADER(BlitParticlesShader, "d:\\VFX\\shader_particle_helper.fx", "vsBlit", "psBlitParticles", 0)

    // The names are ours, after those above: the shaders for any number of bones, which RuffKing no longer has.
    DEFINE_SHADER(Skin_Overlay,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=0")
    DEFINE_SHADER(Skin_Overlay_BlendFrames,
        "d:\\vfx\\shader_particles_skin_overlay.fx", "vsSkinOverlay", "psSkinOverlay", "NUM_BONES=0;BLEND_FRAMES")
    DEFINE_SHADER(Skin_Overlay_Distort,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=0;DISTORT_MAPPING")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=0;DISTORT_MAPPING;DISTORT_NORMAL_MAP")
    DEFINE_SHADER(Skin_Overlay_Distort_NormalMap_BlendFrames,
        "d:\\vfx\\shader_particles_skin_overlay_dlc.fx", "vsSkinOverlay", "psSkinOverlay",
        "NUM_BONES=0;DISTORT_MAPPING;DISTORT_NORMAL_MAP;BLEND_FRAMES")
}
#endif // VFX_CPARTICLESHADERS_H
