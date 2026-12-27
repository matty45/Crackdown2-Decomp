// hkProperty: a property of a Havok world object, RuffKing's and Burn's names and layout. CD2 walks an array of them, 16 bytes
// each, comparing the key at 0 and reading the value at 8 (0x82298B28).
#ifndef HAVOK_HKPROPERTY_H
#define HAVOK_HKPROPERTY_H

#include "cd2/layout.h"
#include "Havok/hkPropertyValue.h"

class hkProperty
{
public:
    unsigned int m_key;              // 0x0
    unsigned int m_alignmentPadding; // 0x4
    hkPropertyValue m_value;         // 0x8

    CD2_LAYOUT_CHECKS(hkProperty,
        CD2_SIZE(hkProperty, 0x10)
        CD2_OFFSET(hkProperty, m_value, 0x8))
};

#endif // HAVOK_HKPROPERTY_H
