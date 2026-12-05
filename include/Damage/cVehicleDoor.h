// Damage::cVehicleDoor (Crackdown 2): STAND-IN. Names and class relationships from RuffKing's
// Damage/cVehicleDoor.h (a cHingedComponent with a limited-hinge motor); its layout is not modelled because no
// matched cVehicle function reads a door field directly. Only the two bodies cVehicle calls are declared:
// CanBeClosed (CD2 0x82601D40, reached through cVehicleDamageManager::RetDoorBySeatID) and RemoveMotor
// (CD2 0x82601618, same caller).
#ifndef DAMAGE_CVEHICLEDOOR_H
#define DAMAGE_CVEHICLEDOOR_H

#include "Damage/cHingedComponent.h"

namespace Damage
{
    class cVehicleDoor : public cHingedComponent
    {
    public:
        // RuffKing's; CD2 0x82601D40, called by cVehicle::CanSeatDoorBeClosed (0x826D6B98).
        bool CanBeClosed();
        // RuffKing's; CD2 0x82601618, called by cVehicle's seat-door motor removal (0x826D6ED0).
        void RemoveMotor();
    };
}

#endif // DAMAGE_CVEHICLEDOOR_H
