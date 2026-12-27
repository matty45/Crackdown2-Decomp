// FNV-1 hashes of strings, by RuffKing's names. CD2 expands them (cScatter::LevelLoaded 0x827AEC00,
// cScatterMeshResources::HandleAttributes 0x8224C280); RenderWare's own is in rw/core/hash.h.
#ifndef FUN_RUNTIME_HASH_H
#define FUN_RUNTIME_HASH_H

#include <string.h>

namespace Fun_Runtime
{
    // The name is ours. CD2's string hash goes through it: the start value is set after the length is known, which a loop
    // in HashString itself does not give.
    inline unsigned int HashBuffer(const char *pData, unsigned int nSize)
    {
        const char *pEnd = pData + nSize;
        unsigned int nHash = 0x811C9DC5;
        for (; pData < pEnd; ++pData)
            nHash = nHash * 0x01000193 ^ (unsigned char)*pData;
        return nHash;
    }

    inline unsigned int HashString(const char *szName)
    {
        return HashBuffer(szName, strlen(szName));
    }

    inline unsigned int HashString(const wchar_t *szName)
    {
        unsigned int nHash = 0x811C9DC5;
        for (; *szName; ++szName)
            nHash = nHash * 0x01000193 ^ *szName;
        return nHash;
    }
}

#endif
