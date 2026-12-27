// hkContactPointAddedEvent: Havok's collision-listener event for a new contact point. Fields and names from RuffKing's
// Havok headers; CD2 0x82707D70 reads the bodies at +0 and +4, the contact point at +0x10 and the material at +0x14.
#ifndef HAVOK_HKCONTACTPOINTADDEDEVENT_H
#define HAVOK_HKCONTACTPOINTADDEDEVENT_H

#include "cd2/layout.h"

class hkCdBody;
class hkContactPoint;
class hkContactPointMaterial;
class hkEntity;

class hkContactPointAddedEvent
{
public:
    enum Type
    {
        TYPE_TOI,
        TYPE_MANIFOLD
    };

    const hkCdBody &m_bodyA;                        // 0x0
    const hkCdBody &m_bodyB;                        // 0x4
    Type m_type;                                    // 0x8
    hkEntity *m_callbackFiredFrom;                  // 0xC
    const hkContactPoint *m_contactPoint;           // 0x10
    hkContactPointMaterial *m_contactPointMaterial; // 0x14
    const float m_projectedVelocity;                // 0x18
    int m_status;                                   // 0x1C
    void *m_internalContactMgr;                     // 0x20

    CD2_LAYOUT_CHECKS(hkContactPointAddedEvent,
        CD2_OFFSET(hkContactPointAddedEvent, m_contactPoint, 0x10)
        CD2_OFFSET(hkContactPointAddedEvent, m_contactPointMaterial, 0x14))

private:
    hkContactPointAddedEvent();
};

#endif // HAVOK_HKCONTACTPOINTADDEDEVENT_H
