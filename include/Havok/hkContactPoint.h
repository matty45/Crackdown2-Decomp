// hkContactPoint: Havok's contact point (position, separating normal with the distance in its fourth word). Layout and
// names from RuffKing's Havok headers; CD2's load bay callbacks (0x827077D0, 0x82707D70) read the position's x, y, z.
#ifndef HAVOK_HKCONTACTPOINT_H
#define HAVOK_HKCONTACTPOINT_H

#include "Havok/hkVector4.h"
#include "cd2/layout.h"

class hkContactPoint
{
public:
    const hkVector4 &getPosition() const { return m_position; }
    const hkVector4 &getSeparatingNormal() const { return m_separatingNormal; }

protected:
    hkVector4 m_position;                   // 0x0
    hkVector4 m_separatingNormal;           // 0x10

    CD2_LAYOUT_CHECKS(hkContactPoint,
        CD2_SIZE(hkContactPoint, 0x20)
        CD2_OFFSET(hkContactPoint, m_position, 0x0))
};

#endif // HAVOK_HKCONTACTPOINT_H
