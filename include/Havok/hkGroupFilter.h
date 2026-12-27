// hkGroupFilter: Havok's layer and system-group collision filter (physics/hkcollide/filter/group/hkgroupfilter.h).
// STAND-IN: RuffKing's and Burn's layout; the virtuals are not declared, since no table of it is built here.
#ifndef HAVOK_HKGROUPFILTER_H
#define HAVOK_HKGROUPFILTER_H

#include "Havok/hkCollisionFilter.h"

class hkGroupFilter : public hkCollisionFilter
{
public:
    int m_nextFreeSystemGroup;               // 0x18
    unsigned int m_collisionLookupTable[32]; // 0x1C

    CD2_LAYOUT_CHECKS(hkGroupFilter,
        CD2_SIZE(hkGroupFilter, 0x9C)
        CD2_OFFSET(hkGroupFilter, m_nextFreeSystemGroup, 0x18)
        CD2_OFFSET(hkGroupFilter, m_collisionLookupTable, 0x1C))
};

#endif // HAVOK_HKGROUPFILTER_H
