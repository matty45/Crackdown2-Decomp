// VEHICLE_CONTROL::cVehicleTrainer (Crackdown 2). RuffKing cVehicleTrainer.obj
// (Libraries/Shared/VehicleController/cVehicleTrainer.cpp), Burn cVehicleTrainer.obj. Only its destructor and what that
// calls are written.
#include "VEHICLE_CONTROL/cVehicleTrainer.h"
#include "GMan/cGameManager.h"
#include "Havok/hkRigidBody.h"
#include "PHYSICS/cPhysicsUniverse.h"
#include "PHYSICS/cPhysicsWorld.h"
#include "gom/game_base.h"
#include "rws/logic.h"

namespace VEHICLE_CONTROL
{
    // CD2 0x82783498.
    cVehicleTrainer::~cVehicleTrainer()
    {
        UnLinkMsg(iMsgBeginPlay);
        UnLinkMsg(RWS::iMsgRunningTick);
        Terminate();
    }

    // CD2 0x82783728, also expanded in the destructor.
    void cVehicleTrainer::Terminate()
    {
        if (m_pfloor)
        {
            PHYSICS::cPhysicsUniverse::m_pPrimaryWorld->removeEntity(m_pfloor);
            m_pfloor = 0;
        }
        m_vVehicleNames.clear();
    }
}
