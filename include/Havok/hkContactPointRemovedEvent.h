// hkContactPointRemovedEvent: Havok's collision-listener event for a contact point that goes away. Fields and names from
// RuffKing's Havok headers; CD2 0x82707888 reads the two entities at +8 and +0xC.
#ifndef HAVOK_HKCONTACTPOINTREMOVEDEVENT_H
#define HAVOK_HKCONTACTPOINTREMOVEDEVENT_H

#include "cd2/layout.h"

class hkContactPointMaterial;
class hkEntity;

class hkContactPointRemovedEvent
{
public:
    const unsigned short m_contactPointId;          // 0x0
    hkContactPointMaterial *m_contactPointMaterial; // 0x4
    hkEntity *m_entityA;                            // 0x8
    hkEntity *m_entityB;                            // 0xC
    hkEntity *m_callbackFiredFrom;                  // 0x10
    void *m_internalContactMgr;                     // 0x14

    CD2_LAYOUT_CHECKS(hkContactPointRemovedEvent,
        CD2_OFFSET(hkContactPointRemovedEvent, m_entityA, 0x8))

private:
    hkContactPointRemovedEvent();
};

#endif // HAVOK_HKCONTACTPOINTREMOVEDEVENT_H
