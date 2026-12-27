// The shaders of cGlobalLightManager.cpp. RuffKing's shaders of these names; the file, entries and defines are what
// CD2 passes to the compiler for each.
#ifndef VFX_CGLOBALLIGHTSHADERS_H
#define VFX_CGLOBALLIGHTSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(GlobalLights, "d:\\vfx\\shader_globallights.fx", "vsGlobalLight", "psGlobalLight", 0)
}
#endif
