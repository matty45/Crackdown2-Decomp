// VFX::cAfterlightSearchlight (Crackdown 2): STAND-IN for the free function that releases one; the class layout is not
// modelled. RuffKing's cafterlight.cpp declares bool FreeALSearchlight(cAfterlightSearchlight **); CD2's copy is
// 0x8278ED80, which cGlobalLightManager::TermAfterLight (0x827FC270) calls for an afterlight whose light-data mode is 3.
#ifndef VFX_CAFTERLIGHTSEARCHLIGHT_H
#define VFX_CAFTERLIGHTSEARCHLIGHT_H

namespace VFX
{
    class cAfterlightSearchlight;
    bool FreeALSearchlight(cAfterlightSearchlight **ppAfterlight);
}

#endif // VFX_CAFTERLIGHTSEARCHLIGHT_H
