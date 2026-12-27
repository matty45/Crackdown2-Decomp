// The shaders of cDeityRay.cpp. RuffKing's shaders of these names; the file, entries and defines are what CD2 passes
// to the compiler for each.
#ifndef VFX_CDEITYRAYSHADERS_H
#define VFX_CDEITYRAYSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(DeityRayOcclude,
        "d:\\vfx\\shader_deityray_occlude.fx", "vsDeityRayOcclude", "psDeityRayOcclude", "NUM_SAMPLES=32")
    DEFINE_SHADER(DeityRay, "d:\\vfx\\shader_deityray.fx", "vsDeityRay", "psDeityRay", 0)
    DEFINE_SHADER(DeityRayBlurOcclusion,
        "d:\\vfx\\shader_deityray_blur_occlusion.fx", "vsDeityRayBlurOcclusion", "psDeityRayBlurOcclusion",
        "FILTER_WIDTH=9;RADIUS_SCALE=1;AMPLITUDE=1")
    DEFINE_SHADER(DeityRayFalloff, "d:\\vfx\\shader_deityray_falloff.fx", "vsDeityRayFalloff", "psDeityRayFalloff", 0)
    DEFINE_SHADER(DeityRayAverage, "d:\\vfx\\shader_deityray_average.fx", "vsDeityRayAverage", "psDeityRayAverage", 0)
    DEFINE_SHADER(DeityRaySampleMips,
        "d:\\vfx\\shader_deityray_sample_mips.fx", "vsDeityRaySampleMips", "psDeityRaySampleMips", 0)
}
#endif
