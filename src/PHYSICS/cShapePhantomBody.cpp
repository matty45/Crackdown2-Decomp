// PHYSICS::cShapePhantomBody (Crackdown 2). RuffKing cShapePhantomBody.obj (Libraries/Shared/Physics/cShapePhantomBody.cpp).
// Only the destructor is written: cVehicleTrainer's (0x82783498) calls it, and its code depends on the registers this one
// leaves alone.
#include "PHYSICS/cShapePhantomBody.h"
#include "gom/game_base.h"

namespace PHYSICS
{
    // CD2 0x82706268: unlinks the 32 body pointers.
    cShapePhantomBody::~cShapePhantomBody()
    {
    }
}
