// STAND-IN: RuffKing's PHYSICS::PICKUP::cPickupManager (Libraries/Shared/Physics/cPickupManager.h). Only the two grid
// list operations cDynamicPickup::ReplicateFieldsRead calls are modelled: CD2 0x8270C100 unlinks a pickup from its
// spatial-grid cell (RemovePickupFromGrid) and 0x8270C048 links it (AddPickupToGrid), both through cPickupBase's
// m_pNextPickup at +0x84. The manager singleton is the .data pointer CD2 reads at 0x83800E20.
#ifndef PHYSICS_CPICKUPMANAGER_H
#define PHYSICS_CPICKUPMANAGER_H
namespace PHYSICS
{
    class cPickupBase;
    namespace PICKUP
    {
        class cPickupManager
        {
        public:
            void AddPickupToGrid(cPickupBase *pPickup);
            void RemovePickupFromGrid(cPickupBase *pPickup);
        };
        extern cPickupManager *g_pPickupManager;
    }
}
#endif
