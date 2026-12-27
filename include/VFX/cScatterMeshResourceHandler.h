// VFX::cScatterMeshResourceHandler: loads the "SCATMESH" resources (Burn's cScatter.h; CD2's table at 0x8214E488).
#ifndef VFX_CSCATTERMESHRESOURCEHANDLER_H
#define VFX_CSCATTERMESHRESOURCEHANDLER_H

#include <xtl.h>
#include "rws/CResourceHandler.h"

namespace VFX
{
    class cScatterMeshResourceHandler : public RWS::CResourceHandler
    {
    private:
        void LoadTexture(const char *name, D3DTexture **texture);

    public:
        virtual void *Load(const char *psName, const char *psType, const char *psResourcePath, RwStream *pStream,
            unsigned int uiStreamSize, unsigned int &uiResourceSize);
        virtual bool UnLoad(const char *pStrType, void *pResource, unsigned int nSize);
        virtual bool IsHandled(const char *psType);

        CD2_LAYOUT_CHECKS(cScatterMeshResourceHandler, CD2_SIZE(cScatterMeshResourceHandler, 0x4))
    };
}

#endif
