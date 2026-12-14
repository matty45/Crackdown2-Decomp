// Editor's GUID-to-entity map: RuffKing's cGUIDLinker object (names from its PDB). CD2 keeps it at 0x8392FAB0 with
// 21000 pooled nodes and 1 << 10 buckets; its code is in src/Editor/cGUIDLinker.cpp.
#ifndef EDITOR_GUID_LINKER_H
#define EDITOR_GUID_LINKER_H

#include <functional>
#include "rws/attributes.h"
#include "fun_runtime/hashtable.h"

namespace Editor
{
    // RuffKing's name; CD2 hashes a GUID by its last word (every lookup reads +0xC first).
    struct CRWGUIDHashFunctor
    {
        unsigned int operator()(const RWS::RWSGUID &Guid) const { return Guid.m_Data[3]; }
    };

    extern Fun_Runtime::cHashTable<RWS::RWSGUID, void *, 10, 21000, CRWGUIDHashFunctor, std::equal_to<RWS::RWSGUID> >
        g_GUIDToEntityMap;
}

#endif // EDITOR_GUID_LINKER_H
