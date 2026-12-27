// Names ours: the god-rays renderer that cGodRaysControl keeps alive, built like cNoiseVolumesManager. Its
// getter (0x827978F8) allocates 0x2C bytes, installs table 0x8214D214, clears +4..+0x24 and sets +0x28 to 1, keeps it in
// the singleton 0x83801130 and initialises it (0x82797988). The table's slot 0 is the deleting destructor shared with
// other cRenderCallbackBase classes (0x82434338, which only restores cRenderCallbackBase's table 0x8214D42C), so the
// destructor is inline and empty; slot 1 is its per-frame render (0x82797D58).
#ifndef unknown_cGodRaysManager_H
#define unknown_cGodRaysManager_H

#include <xtl.h>
#include "cd2/layout.h"
#include "unknown/cRenderCallbackBase.h"

namespace VFX
{
    class cShader;
    template <class Traits> class cDefinedShader;
    struct cShader_GodRaysRaysRect_Traits;
}

namespace unknown
{
    struct cGodRaysManager : public cRenderCallbackBase
    {
        cGodRaysManager()
        {
            m_pTexture = 0;
            m_pColourSurface = 0;
            m_pRestoreDepthShader = 0;
            m_pRadialBlurShader = 0;
            m_pRaysRectShader = 0;
            m_pAddRaysShader = 0;
            m_pOcclusionQuery = 0;
            m_bQueryIssued = 0;
            m_bVisible = 1;
        }
        // CD2 0x82797D58, slot 1 (see cRenderCallbackBase).
        virtual void Render(void *pView);

        // CD2 0x82797BB8, name ours: creates the texture and the two surfaces, whose size is the screen's over the
        // surface divisor. A BOOL: its caller tests the whole register.
        BOOL CreateTargets();

        // CD2 0x82797988: creates the shaders and registers the console commands.
        bool Initialize();

        D3DTexture *m_pTexture;                             // 0x04
        D3DSurface *m_pColourSurface;                       // 0x08
        D3DSurface *m_pDepthSurface;                        // 0x0C
        D3DQuery *m_pOcclusionQuery;                        // 0x10
        VFX::cShader *m_pRestoreDepthShader;                // 0x14
        VFX::cShader *m_pRadialBlurShader;                  // 0x18
        VFX::cDefinedShader<VFX::cShader_GodRaysRaysRect_Traits> *m_pRaysRectShader; // 0x1C
        VFX::cShader *m_pAddRaysShader;                     // 0x20
        int m_bQueryIssued;                                 // 0x24
        int m_bVisible;                                     // 0x28

        CD2_LAYOUT_CHECKS(cGodRaysManager,
            CD2_SIZE(cGodRaysManager, 0x2C)
            CD2_OFFSET(cGodRaysManager, m_pOcclusionQuery, 0x10)
            CD2_OFFSET(cGodRaysManager, m_pRestoreDepthShader, 0x14)
            CD2_OFFSET(cGodRaysManager, m_pAddRaysShader, 0x20)
            CD2_OFFSET(cGodRaysManager, m_bVisible, 0x28))
    };

    // CD2 0x827978F8 (name ours): creates the singleton on first use.
    cGodRaysManager *RetGodRaysManager();
}

#endif
