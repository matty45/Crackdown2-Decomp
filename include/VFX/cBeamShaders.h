// The shaders of cBeamData.cpp. RuffKing's shaders of these names; the file, entries and defines are what CD2 passes
// to the compiler for each.
#ifndef VFX_CBEAMSHADERS_H
#define VFX_CBEAMSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(Beam, "d:\\vfx\\shader_globallights.fx", "vsGlobalLight", "psGlobalLight", 0)
}
#endif
