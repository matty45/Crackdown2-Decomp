// The shaders of cBeaconExplosionEffect.cpp. RuffKing's shaders of these names; the file, entries and defines are
// what CD2 passes to the compiler for each.
#ifndef VFX_CBEACONEXPLOSIONSHADERS_H
#define VFX_CBEACONEXPLOSIONSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(PassThroughAlpha, "d:\\VFX\\shader_PostPro.fx", "PassThroughVS", "PassThroughAlphaPS", 0)
}
#endif
