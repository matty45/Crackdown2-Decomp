// God-ray console controls: descriptive C++ names ours, from CD2's registrations in
// 0x82797988. "grblock" is described there as "God Rays Cloud Block Factor".
// The callback ABI is Cmd::cConsoleCommand::Add's (context, wide argument string).
#ifndef VFX_GODRAYS_H
#define VFX_GODRAYS_H

#include <xtl.h>
#include <d3dx9.h>

namespace VFX
{
    // What the rays' rendering reads and calls outside its file, names ours: the far clipping distance (CD2 0x83096088, 6000),
    // the direction of the sun's light (0x832080A8) and the transposed view and projection matrix (0x82B8CBA8).
    extern float g_fFarClip;
    extern D3DXVECTOR3 g_vSunDirection;
    void GetViewProjection(D3DXMATRIX *pMatrix);

    // CD2 0x827964B8.
    void SetGodRaysCloudBlockFactor(void *context, wchar_t *argument);
    // "grfalloff", CD2 0x827964E8.
    void SetGodRaysFalloffFactor(void *context, wchar_t *argument);
    // "grmagf", CD2 0x82796518.
    void SetGodRaysMagnificationFactor(void *context, wchar_t *argument);
    // "grraysize", CD2 0x82796548.
    void SetGodRaysSize(void *context, wchar_t *argument);
    // "grsurfdiv", described in the registrations as "God Rays Resolution (Surface divisior)": CD2 0x82796578 stores the
    // clamped divisor and rebuilds the targets.
    void SetGodRaysSurfaceDivisor(void *context, wchar_t *argument);
    // "grmode", CD2 0x827965F0.
    void SetGodRaysMode(void *context, wchar_t *argument);
    // "grtry", CD2 0x82796620.
    // Keep the command's own name: the setting's broader purpose is not recovered yet.
    void SetGodRaysTry(void *context, wchar_t *argument);
}

#endif
