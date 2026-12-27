// rws/txtresource.cpp: RuffKing's Libraries/Shared/RWStudio/game_framework/source/framework/toolkits/txtresource/
// txtresource.cpp. The loader of the "TEXT" and "BIN" resources: a resource is its file's bytes.
#include <string.h>
#include "rws/CTextResource.h"
#include "fun_runtime/heap.h"
#include "rw/rwstream.h"

namespace RWS
{
    namespace
    {
        CTextResource gCTextResource;
    }

    // CD2 0x82767080.
    void *CTextResource::Load(const char *psName, const char *psType, const char *psResourcePath, RwStream *pStream,
        unsigned int uiStreamSize, unsigned int &uiResourceSize)
    {
        void *pResource = 0;
        if (uiStreamSize)
        {
            pResource = Fun_Runtime::FunMalloc(uiStreamSize, 16, 0);
            RwStreamRead(pStream, pResource, uiStreamSize);
        }
        uiResourceSize = uiStreamSize;
        return pResource;
    }

    // CD2 0x82767110.
    bool CTextResource::IsHandled(const char *psType)
    {
        if (strcmp(psType, "TEXT") == 0 || strcmp(psType, "BIN") == 0)
            return true;
        return false;
    }

    // CD2 0x8244BA28, folded with another class's.
    bool CTextResource::UnLoad(const char *pStrType, void *pResource, unsigned int nSize)
    {
        if (pResource)
            Fun_Runtime::FunFree(pResource);
        return true;
    }
}
