// hkPropertyValue: the value of a property of a Havok world object, RuffKing's and Burn's names and layout. CD2's getProperty
// (0x82298B28) returns the eight bytes; cRayCast::FillInResults (0x82274678) stores their low word as a pointer.
#ifndef HAVOK_HKPROPERTYVALUE_H
#define HAVOK_HKPROPERTYVALUE_H

#include "cd2/layout.h"

struct hkPropertyValue
{
    unsigned __int64 m_data; // 0x0

    hkPropertyValue() {}
    void *getPtr() const { return reinterpret_cast<void *>(static_cast<unsigned long>(m_data)); }

    CD2_LAYOUT_CHECKS(hkPropertyValue,
        CD2_SIZE(hkPropertyValue, 8))
};

#endif // HAVOK_HKPROPERTYVALUE_H
