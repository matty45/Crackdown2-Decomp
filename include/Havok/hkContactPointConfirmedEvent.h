// hkContactPointConfirmedEvent: Havok's collision-listener event for a contact point that enters the solver. Fields and
// names from RuffKing's Havok headers; CD2 0x827077D0 reads the collidables at +0 and +4 and the contact point at +0xC.
#ifndef HAVOK_HKCONTACTPOINTCONFIRMEDEVENT_H
#define HAVOK_HKCONTACTPOINTCONFIRMEDEVENT_H

#include "cd2/layout.h"

class hkCollidable;
class hkContactPoint;
class hkContactPointMaterial;
class hkEntity;

class hkContactPointConfirmedEvent
{
public:
    const hkCollidable &m_collidableA;              // 0x0
    const hkCollidable &m_collidableB;              // 0x4
    hkEntity *m_callbackFiredFrom;                  // 0x8
    hkContactPoint *m_contactPoint;                 // 0xC
    hkContactPointMaterial *m_contactPointMaterial; // 0x10
    const float m_projectedVelocity;                // 0x14
    const int m_type;                               // 0x18

    CD2_LAYOUT_CHECKS(hkContactPointConfirmedEvent,
        CD2_OFFSET(hkContactPointConfirmedEvent, m_contactPoint, 0xC))

private:
    hkContactPointConfirmedEvent();
};

#endif // HAVOK_HKCONTACTPOINTCONFIRMEDEVENT_H
