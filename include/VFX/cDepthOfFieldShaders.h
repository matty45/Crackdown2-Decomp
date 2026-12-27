// The shaders of cDepthOfField.cpp. RuffKing's shaders of these names; the file, entries and defines are what CD2
// passes to the compiler for each.
#ifndef VFX_CDEPTHOFFIELDSHADERS_H
#define VFX_CDEPTHOFFIELDSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(DOFCalcBlur, "d:\\vfx\\shader_dof_calc_blur.fx", "vsDOFCalcBlur", "psDOFCalcBlur", 0)
    DEFINE_SHADER(DOF, "d:\\vfx\\shader_dof.fx", "vsDOF", "psDOF", "NUM_SAMPLES=7;")
}
#endif
