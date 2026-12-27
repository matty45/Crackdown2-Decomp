// Kaim::CVector (Crackdown 2): RenderWare AI's (Kynapse) point, with RuffKing's layout of three floats. CD2's
// cStaticInterestingObject::MarkNearbyPedestrianNodes (0x82455B90) builds one on the stack for CFindNearestData.
#ifndef KAIM_CVECTOR_H
#define KAIM_CVECTOR_H

#include "cd2/layout.h"

namespace Kaim
{
    class CVector
    {
    public:
        CVector(float fX, float fY, float fZ) : x(fX), y(fY), z(fZ) {}

        float x;
        float y;
        float z;

        CD2_LAYOUT_CHECKS(CVector,
            CD2_SIZE(CVector, 0xC))
    };
}

#endif // KAIM_CVECTOR_H
