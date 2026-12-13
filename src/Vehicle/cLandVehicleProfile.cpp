// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "fun_runtime/retval.h"
#include "Vehicle/cLandVehicleProfile.h"
#include "rws/classfactory.h"

namespace Vehicle
{
    RWS::CAttributeHandler *cLandVehicleProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cLandVehicleProfile;
    }

    const char *cLandVehicleProfile::RetClassName() const
    {
        return "cLandVehicleProfile";
    }

    cLandVehicleProfile::~cLandVehicleProfile()
    {
    }

    // CD2 0x826A4088: primary table slot 3; clears the two axle flags.
    void cLandVehicleProfile::SetupMultiAxles()
    {
        m_bMultiAxleFlagA = false;
        m_bMultiAxleFlagB = false;
    }

    static RWS::CClassFactory::CRegistrar cLandVehicleProfileRegistrar(
        "cLandVehicleProfile", cLandVehicleProfile::MakeNew, 0x8E0, false);

    Fun_Runtime::RetVal cLandVehicleProfile::Term()
    {
        return Ret_OK;
    }
}
