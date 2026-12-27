// Vehicle::cVehicleSeat (Crackdown 2). RuffKing and Burn cVehicleSeat.obj (Libraries/Shared/Vehicle/cVehicleSeat.cpp).
#include "Vehicle/cVehicleSeat.h"

namespace Vehicle
{
    // CD2 0x826DFBE8: a seat somebody is getting into or out of is in transition.
    eVehicleSeatStatus cVehicleSeat::RetStatus()
    {
        if (RetInteractor())
            return eVSS_Transition;
        if (RetOccupant())
            return m_bEjecting ? eVSS_Transition : eVSS_Occupied;
        return eVSS_Unoccupied;
    }
}
