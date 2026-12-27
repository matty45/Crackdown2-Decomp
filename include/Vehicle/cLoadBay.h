// Vehicle::cLoadBay (Crackdown 2): STAND-IN; the class is in neither reference build and nothing in CD2 names it, so the
// class, method and field names are ours, after what the code does. cTruck embeds one at 0x3080 (0x210 bytes): when the
// land vehicle data says the truck has a load bay, HandleAttributes (0x8232EBA8) gives it the box of the bay, the
// truck's rigid body gets it as a collision listener, and the action update (0x826CB668) calls Update. A body that
// touches the owner inside the box is held for a few updates, and Update gives each held body the owner's velocity at its
// position, so that a load moves with the truck. Table 0x821394A0: hkCollisionListener's five slots, then Init.
#ifndef VEHICLE_CLOADBAY_H
#define VEHICLE_CLOADBAY_H

#include "cd2/layout.h"
#include "Havok/hkCollisionListener.h"
#include "PHYSICS/cOBBox.h"
#include "PHYSICS/cBody.h"
#include "fun_runtime/safedeletablepointer.h"

namespace Vehicle
{
    // One body in the bay (0x14 bytes). The byte is set to 6 at each contact (0x82707C00); no code seen reads it.
    struct tLoadBayBody
    {
        tLoadBayBody() : m_nContactCount(0) {}

        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_pBody; // 0x0
        unsigned char m_nContactCount;                              // 0x10

        CD2_LAYOUT_CHECKS(tLoadBayBody,
            CD2_SIZE(tLoadBayBody, 0x14)
            CD2_OFFSET(tLoadBayBody, m_nContactCount, 0x10))
    };

    class cLoadBay : public hkCollisionListener
    {
    public:
        cLoadBay() : m_pOwner(0), m_bActive(false) {}
        virtual void contactPointAddedCallback(hkContactPointAddedEvent &event);            // 0: 0x82707D70
        virtual void contactPointConfirmedCallback(hkContactPointConfirmedEvent &event);    // 1: 0x827077D0
        virtual void contactPointRemovedCallback(hkContactPointRemovedEvent &event);        // 2: 0x82707888
        virtual void Init(PHYSICS::cBody *pOwner, const PHYSICS::cOBBox &box);              // 5: 0x82707750
        void Update();

    private:
        void HoldBody(PHYSICS::cBody *pBody);

        enum { MAX_BODIES = 20 };

        PHYSICS::cBody *m_pOwner;               // 0x4
        PHYSICS::cOBBox m_Box;                  // 0x10: the bay in world space, moved by Update
        tLoadBayBody m_aBodies[MAX_BODIES];     // 0x60
        Fun_Runtime::Vec3 m_vOffset;            // 0x1F0: the bay's position in the owner's space
        bool m_bActive;                         // 0x200

        CD2_LAYOUT_CHECKS(cLoadBay,
            CD2_SIZE(cLoadBay, 0x210)
            CD2_OFFSET(cLoadBay, m_Box, 0x10)
            CD2_OFFSET(cLoadBay, m_aBodies, 0x60)
            CD2_OFFSET(cLoadBay, m_vOffset, 0x1F0)
            CD2_OFFSET(cLoadBay, m_bActive, 0x200))
    };
}

#endif // VEHICLE_CLOADBAY_H
