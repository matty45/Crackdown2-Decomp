// src/PHYSICS/cCollisionFilter.cpp
//
// RuffKing and Burn cCollisionFilter.obj (Libraries/Shared/Physics/cCollisionFilter.cpp): PHYSICS::cCustomGroupFilter,
// the physics world's collision filter. Only the function that cRayCast::CastRayObject needs in its link is here; the
// ranges and their evidence are in config/splits.txt.

#include "PHYSICS/cCustomGroupFilter.h"

namespace PHYSICS
{
    void cCustomGroupFilter::SetMatchBody(cBody *pMatchBody)
    {
        m_pMatchGameObject = pMatchBody;
    }
}
