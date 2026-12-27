// RWS::CResourceManager: STAND-IN, only the lookup by GUID (RuffKing's cresourcemanager.h; CD2 0x82F050B0). It returns the
// resource's data and stores its type, size and name through the pointers that are not null.
#ifndef RWS_CRESOURCEMANAGER_H
#define RWS_CRESOURCEMANAGER_H

namespace RWS
{
    class RWSGUID;

    class CResourceManager
    {
    public:
        static const void *FindById(const RWSGUID *_pResId, const char **_pResType, unsigned int *_uiResDataSize,
            const char **_pResName);
    };
}

#endif
