// VFX::cAfterlightBase (Crackdown 2): STAND-IN for the virtual interface only; the data layout is not modelled.
// RuffKing's cAfterlight.h declares its three virtual slots in this order: Init (0), SetColour (1) and SetToDRender (2).
// CD2's SetColour (0x827FB730) reaches the afterlight's second slot through m_pAfterLightBase, so only that slot order
// is used here. Afterlights are released by the free functions in cAfterlight*.h, not through a virtual destructor.
#ifndef VFX_CAFTERLIGHTBASE_H
#define VFX_CAFTERLIGHTBASE_H

#include "GameRenderer/cFrame.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/rgba.h"

namespace VFX
{
    class cLightData;
    class cGlobalLight;
    class cAfterlightBase;

    // CD2 0x827FC098: builds the concrete afterlight selected by pData->m_Mode. Its body (an open task) takes only
    // these three arguments, so it is a free function in CD2, not the manager member the later reference build has.
    // The name is ours.
    void CreateAfterLight(cAfterlightBase **ppAfterLight, const cLightData *pData, cGlobalLight *pGlobalLight);

    // RuffKing's name; its body there is the whole function, this test first. CD2 has the test at each of the calls and
    // the rest out of line (0x827FC098, which does not test), so here the test is an inline function around it.
    inline void InitAfterLight(cAfterlightBase **ppAfterLight, const cLightData *pData, cGlobalLight *pGlobalLight)
    {
        if (!*ppAfterLight)
            CreateAfterLight(ppAfterLight, pData, pGlobalLight);
    }

    class cAfterlightBase
    {
    public:
        virtual void Init(const cLightData *pData, const cFrame &ParentFrame, const Fun_Runtime::Mtx &mRelative);
        virtual void SetColour(Fun_Runtime::RGBAReal inscatter, Fun_Runtime::RGBAReal diffuse);
        virtual void SetToDRender(bool bToDRender);
    };
}

#endif // VFX_CAFTERLIGHTBASE_H
