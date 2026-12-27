// The shaders of cPostProcessControl.cpp. RuffKing's shaders of these names; the file, entries and defines are what
// CD2 passes to the compiler for each.
#ifndef VFX_CPOSTPROCESSSHADERS_H
#define VFX_CPOSTPROCESSSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(PostProcess, "d:\\VFX\\shader_PostPro.fx", "PostProcessVS", "PostProcessPS", 0)
    DEFINE_SHADER(PostProcess_Simple,
        "d:\\VFX\\shader_PostPro.fx", "PostProcessVS", "PostProcessPS", "SIMPLE_POST_PROCESS")
}
#endif
