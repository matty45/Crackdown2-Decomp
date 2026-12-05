// VFX::cAfterlightSpherical (Crackdown 2): STAND-IN for the free function that releases one; the class layout is not
// modelled. RuffKing's cafterlight.cpp declares bool FreeALSpherical(cAfterlightSpherical **); CD2's copy is
// 0x8278EEC8, which cGlobalLightManager::TermAfterLight (0x827FC270) calls for an afterlight whose light-data mode is 2.
#ifndef VFX_CAFTERLIGHTSPHERICAL_H
#define VFX_CAFTERLIGHTSPHERICAL_H

namespace VFX
{
    class cAfterlightSpherical;
    bool FreeALSpherical(cAfterlightSpherical **ppAfterlight);
}

#endif // VFX_CAFTERLIGHTSPHERICAL_H
