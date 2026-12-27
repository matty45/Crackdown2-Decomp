// The shaders of cScatterMeshResources.cpp. RuffKing's shaders of these names; the file, entries and defines are what
// CD2 passes to the compiler for each.
#ifndef VFX_CSCATTERMESHSHADERS_H
#define VFX_CSCATTERMESHSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(Scatter_Unpack, "d:\\vfx\\shader_scatter_unpack.fx", "vsScatterUnpack", "psScatterUnpack", "")
    DEFINE_SHADER(Scatter_Unpack_Indexed,
        "d:\\vfx\\shader_scatter_unpack.fx", "vsScatterUnpack", "psScatterUnpack", "INDEXED")
}
#endif
