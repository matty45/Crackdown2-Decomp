// VEHICLE_CONTROL::CSpeedCalculator: STAND-IN. RuffKing's class (SpeedCalculator.h) is 0x28 bytes: the route-data pointer
// at 0, the buffer size at 4 and two cVector buffers at 8 and 0x18. CCarController embeds it at 0x9A8 (RuffKing 0x9D8
// minus CD2's 0x30), which gives CD2's 0x28 bytes up to the lateral-acceleration table. Only the call
// CCarController::GetBrakeOptimalSpeed makes is declared (CD2 0x82209B40, outside the scaffolded files); the buffers stay
// opaque storage.
#ifndef VEHICLE_CONTROL_CSPEEDCALCULATOR_H
#define VEHICLE_CONTROL_CSPEEDCALCULATOR_H

#include "cd2/layout.h"

namespace VEHICLE_CONTROL
{
    class CSpeedCalculator
    {
    public:
        // RuffKing's name and parameters; CD2 0x82209B40.
        float GetBrakeAdjustedOptimalSpeed(int iWaypoint, float fTopSpeed, float fLateral, float fBraking);
    private:
        void *m_pRouteData;                     // 0x0
        int m_iBufferSize;                      // 0x4
        unsigned char m_unmodelled8[0x28 - 0x8];
        CD2_LAYOUT_CHECKS(CSpeedCalculator,
            CD2_SIZE(CSpeedCalculator, 0x28)
            CD2_OFFSET(CSpeedCalculator, m_iBufferSize, 4))
    };
}

#endif // VEHICLE_CONTROL_CSPEEDCALCULATOR_H
