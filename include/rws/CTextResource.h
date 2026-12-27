// RWS::CTextResource: loads the "TEXT" and "BIN" resources (RuffKing's txtresource.h; CD2's table at 0x82145FF0).
#ifndef RWS_CTEXTRESOURCE_H
#define RWS_CTEXTRESOURCE_H

#include "rws/CResourceHandler.h"

namespace RWS
{
    class CTextResource : public CResourceHandler
    {
    public:
        virtual bool UnLoad(const char *pStrType, void *pResource, unsigned int nSize);
        virtual void *Load(const char *psName, const char *psType, const char *psResourcePath, RwStream *pStream,
            unsigned int uiStreamSize, unsigned int &uiResourceSize);
        virtual bool IsHandled(const char *psType);

        CD2_LAYOUT_CHECKS(CTextResource, CD2_SIZE(CTextResource, 0x4))
    };
}

#endif
