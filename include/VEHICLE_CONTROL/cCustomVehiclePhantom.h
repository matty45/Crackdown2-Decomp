// VEHICLE_CONTROL::cCustomVehiclePhantom (STAND-IN): RuffKing's names. CD2's table is 0x8214BE10, which overrides Term,
// the two enter and leave callbacks and adds Init (0x8277EB28).
#ifndef VEHICLE_CONTROL_CCUSTOMVEHICLEPHANTOM_H
#define VEHICLE_CONTROL_CCUSTOMVEHICLEPHANTOM_H

#include "Vehicle/cVehiclePathPhantom.h"

namespace VEHICLE_CONTROL
{
    class cVehicleTrainer;

    class cCustomVehiclePhantom : public Vehicle::cVehiclePathPhantom
    {
    public:
        // Inline: CD2's table shares cObjectPathPhantom's deleting destructor (0x82707EA0).
        virtual ~cCustomVehiclePhantom() {}
        virtual Fun_Runtime::RetVal Init(cVehicleTrainer *pVehicleTrainer, Vehicle::cVehicle *pOwner, float fMinRange,
            float fMaxRange, float fTimeAhead, unsigned int nCollisionLayer);
        virtual Fun_Runtime::RetVal Term();

    protected:
        virtual void OnGameObjectEnter(cGameBase *pGB);
        virtual void OnGameObjectLeave(cGameBase *pGB);
        cVehicleTrainer *m_pVehicleTrainer;

        CD2_LAYOUT_CHECKS(cCustomVehiclePhantom,
            CD2_SIZE(cCustomVehiclePhantom, 0x2F0)
            CD2_OFFSET(cCustomVehiclePhantom, m_pVehicleTrainer, 0x2E0))
    };
}

#endif // VEHICLE_CONTROL_CCUSTOMVEHICLEPHANTOM_H
