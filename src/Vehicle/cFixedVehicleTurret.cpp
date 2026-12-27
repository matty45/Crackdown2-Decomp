// src/Vehicle/cFixedVehicleTurret.cpp
//
// RuffKing and Burn cFixedVehicleTurret.obj (Libraries/Shared/Vehicle/cFixedVehicleTurret.cpp). Only the constructor is
// here: cAgencyTank's constructor needs it in its link, because the compiler orders the table stores before the call by
// what it knows about this function.

#include "Vehicle/cFixedVehicleTurret.h"

namespace Vehicle
{
    cFixedVehicleTurret::cFixedVehicleTurret()
    {
        m_bHasTarget = false;
        m_bFiring = false;
        m_pParent = NULL;
        m_pReplicationHost = NULL;
        m_fTurretYaw = 0.0f;
        m_fTurretPitch = 0.0f;
        m_fYawRate = 10.0f;
        m_fPitchRate = 10.0f;
        m_fMinPitch = -45.0f;
        m_fMaxPitch = 3.0f;
        m_fMinYawRate = -40.0f;
        m_fMaxYawRate = 40.0f;
        m_fTargetYaw = 0.0f;
        m_fTargetPitch = 0.0f;
        m_fYawInterpRate = 50.0f;
        m_fPitchInterpRate = 20.0f;
    }
}
