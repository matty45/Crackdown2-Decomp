// src/Editor/cGUIDLinker.cpp
//
// RuffKing's cGUIDLinker object: the editor's GUID-to-entity map and the GUID handler base that registers entities in
// it. CD2's object is 0x828860B8..0x82886688 (FindEntityInMap, ~cGUIDEventHandlerBase, AddEntityToMap, the map's
// constructor, Insert, Remove and its pool's deleting destructor), with the map's initializer 0x83021630 and at-exit
// destructor 0x83044670. Its matched functions are listed in config/matched_functions.json.

#include "cd2/memory.h"
#include "editor/guid_event_handler.h"
#include "editor/guid_linker.h"

namespace Editor
{
    Fun_Runtime::cHashTable<RWS::RWSGUID, void *, 10, 21000, CRWGUIDHashFunctor, std::equal_to<RWS::RWSGUID> >
        g_GUIDToEntityMap;

    // CD2 0x828860B8 (static in CD2: its callers pass only the GUID).
    void *cGUIDLinkerBase::FindEntityInMap(const RWS::RWSGUID &searchGUID)
    {
        void **ppEntity = g_GUIDToEntityMap.find(searchGUID);
        return ppEntity ? *ppEntity : 0;
    }

    // CD2 0x82886178.
    cGUIDEventHandlerBase::~cGUIDEventHandlerBase()
    {
        if (!(m_GUID == g_GUIDNull))
        {
            g_GUIDToEntityMap.Remove(m_GUID);
            m_GUID.Clear();
        }
    }

    // CD2 0x82886228.
    void cGUIDEventHandlerBase::AddEntityToMap(const RWS::RWSGUID &searchGUID, void *pEntity)
    {
        g_GUIDToEntityMap.Insert(searchGUID, pEntity);
        m_GUID = searchGUID;
    }
}
