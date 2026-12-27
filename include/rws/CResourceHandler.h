// RWS::CResourceHandler: STAND-IN, the interface of a resource type's loader. Burn's CResourceHandler.h; CD2's tables have
// its nine slots in the same order (cScatterMeshResourceHandler's at 0x8214E488).
#ifndef RWS_CRESOURCEHANDLER_H
#define RWS_CRESOURCEHANDLER_H

#include "cd2/layout.h"
#include "rw/rwstream.h"

namespace ResourceManager
{
    class cStreamingResource;
}

namespace RWS
{
    class CResourceHandler
    {
    public:
        virtual void Open() {}
        virtual void Close() {}
        virtual bool IsHandled(const char *psType) = 0;
        virtual void *Load(const char *psName, const char *psType, const char *psResourcePath, RwStream *pStream,
            unsigned int uiStreamSize, unsigned int &uiResourceSize) = 0;
        virtual bool UnLoad(const char *pStrType, void *pResource, unsigned int nSize) = 0;
        // CD2 0x82F06F68 and 0x824E23F8.
        CResourceHandler();
        virtual ~CResourceHandler();
        virtual void FixupStreamed_LoadThread(void *, unsigned int, const char *) {}
        // CD2 0x82781FA8.
        virtual void *FixupStreamed_MainThread(ResourceManager::cStreamingResource *, void *pData, unsigned int,
            const char *) { return pData; }
        virtual void ReleaseStreamed(void *, const char *, unsigned int) {}

        CD2_LAYOUT_CHECKS(CResourceHandler, CD2_SIZE(CResourceHandler, 0x4))
    };
}

#endif
