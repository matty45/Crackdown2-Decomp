// VEHICLE_CONTROL::cTrainingRouteData (STAND-IN): RuffKing's name and only member. CD2 copies its 16-byte waypoints word
// by word (0x82782E90); cVehicleTrainer holds one at 0x5C.
#ifndef VEHICLE_CONTROL_CTRAININGROUTEDATA_H
#define VEHICLE_CONTROL_CTRAININGROUTEDATA_H

#include "cd2/layout.h"
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/vector.h"

namespace VEHICLE_CONTROL
{
    class cTrainingRouteData
    {
    public:
        Fun_Runtime::cVector<Fun_Runtime::OldVec3> m_vWaypoints;

        CD2_LAYOUT_CHECKS(cTrainingRouteData, CD2_SIZE(cTrainingRouteData, 0x10))
    };
}

#endif // VEHICLE_CONTROL_CTRAININGROUTEDATA_H
