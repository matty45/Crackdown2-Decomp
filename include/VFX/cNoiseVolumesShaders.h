// The shaders of cNoiseVolumesControl.cpp. No reference build has these shaders, so the names are ours; the file,
// entries and defines are what CD2 passes to the compiler for each.
#ifndef VFX_CNOISEVOLUMESSHADERS_H
#define VFX_CNOISEVOLUMESSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(NoiseVolumes1Octaves, "d:\\VFX\\shader_noisevolumes.fx", "NoiseVS", "NoisePS", "NUM_OCTAVES=1")
    DEFINE_SHADER(NoiseVolumes2Octaves, "d:\\VFX\\shader_noisevolumes.fx", "NoiseVS", "NoisePS", "NUM_OCTAVES=2")
    DEFINE_SHADER(NoiseVolumes3Octaves, "d:\\VFX\\shader_noisevolumes.fx", "NoiseVS", "NoisePS", "NUM_OCTAVES=3")
    DEFINE_SHADER(NoiseVolumes4Octaves, "d:\\VFX\\shader_noisevolumes.fx", "NoiseVS", "NoisePS", "NUM_OCTAVES=4")
    DEFINE_SHADER(NoiseVolumes5Octaves, "d:\\VFX\\shader_noisevolumes.fx", "NoiseVS", "NoisePS", "NUM_OCTAVES=5")
    DEFINE_SHADER(NoiseVolumesPassThrough, "d:\\VFX\\shader_noisevolumes.fx", "PassThroughVS", "PassThroughPS", 0)
    DEFINE_SHADER(NoiseVolumesRestoreDepth, "d:\\VFX\\shader_noisevolumes.fx", "PassThroughVS", "RestoreDepthPS", 0)
    DEFINE_SHADER(NoiseVolumesFogCompose, "d:\\VFX\\shader_noisevolumes.fx", "PassThroughVS", "FogComposePS", 0)
    DEFINE_SHADER(NoiseVolumesFogComposeEdge, "d:\\VFX\\shader_noisevolumes.fx", "PassThroughVS", "FogComposeEdgePS", 0)
    DEFINE_SHADER(NoiseVolumesEdgeDetect, "d:\\VFX\\shader_noisevolumes.fx", "PassThroughVS", "EdgeDetectPS", 0)
}
#endif
