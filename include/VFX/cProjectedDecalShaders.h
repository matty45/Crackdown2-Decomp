// The shaders of cProjectedDecal.cpp. RuffKing's shaders of these names; the file, entries and defines are what CD2
// passes to the compiler for each.
#ifndef VFX_CPROJECTEDDECALSHADERS_H
#define VFX_CPROJECTEDDECALSHADERS_H
#include "VFX/cDefinedShader.h"
namespace VFX
{
    DEFINE_SHADER(SphericalDecal,
        "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal", "SPHERICAL")
    DEFINE_SHADER(SphericalDecalMultiply,
        "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal", "SPHERICAL;MULTIPLICATIVE_BLEND")
    DEFINE_SHADER(PlanarDecal, "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal", "PLANAR")
    DEFINE_SHADER(PlanarDecalMultiply,
        "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal", "PLANAR;MULTIPLICATIVE_BLEND")
    DEFINE_SHADER(HemisphericalDecal,
        "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal", "HEMISPHERICAL")
    DEFINE_SHADER(HemisphericalDecalMultiply,
        "d:\\vfx\\shader_projected_decal.fx", "vsSphericalDecal", "psSphericalDecal",
        "HEMISPHERICAL;MULTIPLICATIVE_BLEND")
    DEFINE_SHADER(LargePlanarDecal,
        "d:\\vfx\\shader_projected_decal_dlc.fx", "vsSphericalDecal", "psSphericalDecal", "PLANAR;LARGE_PLANAR")
    DEFINE_SHADER(LargePlanarDecalMultiply,
        "d:\\vfx\\shader_projected_decal_dlc.fx", "vsSphericalDecal", "psSphericalDecal",
        "PLANAR;LARGE_PLANAR;MULTIPLICATIVE_BLEND")
    DEFINE_SHADER(ClippedPlanarDecal, "d:\\vfx\\shader_projected_decal_dlc.fx", "vsSphericalDecalClipped", 0, "PLANAR")
}
#endif
