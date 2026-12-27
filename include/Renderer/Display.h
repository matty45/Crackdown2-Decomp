// The Direct3D device the game renders with (RuffKing: g_pDevice, in Renderer/Display.cpp).
#ifndef RENDERER_DISPLAY_H
#define RENDERER_DISPLAY_H

#include <xtl.h>
#include "cd2/layout.h"

// STAND-IN, the type's and the object's names ours: CD2's 441 readers of the device take the address of the object at
// 0x832BCBB8 and load the word at 4, so the device is a member, not a variable of its own. The accessor is ours: a function
// of the object (cGodRaysManager::Initialize, 0x82797988) gives CD2's order of the two loads, the member read directly not.
struct tDisplay
{
    unsigned int m_unmodelled0;
    D3DDevice *m_pDevice;       // 0x4

    D3DDevice *GetDevice() const { return m_pDevice; }

    CD2_LAYOUT_CHECKS(tDisplay,
        CD2_OFFSET(tDisplay, m_pDevice, 0x4))
};

extern tDisplay g_Display;

// CD2 0x821EA578 and 0x829149E0, names ours: with the renderer on its own thread, the first stops that thread and takes
// the device over for the caller, the second gives it back.
void AcquireDevice();
void ReleaseDevice();

#endif
