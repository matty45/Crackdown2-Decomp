// VFX::SphericalDecalVertex: RuffKing's decal vertex (its cProjectedDecal.cpp defines it), 0x30 bytes as CD2's
// cProjectedDecal::InitBuffers (0x827A6F38) sizes the vertex block; cProjectedDecal::Update (0x827A7498) reads Time
// at 0x2C. Members and order from RuffKing.
#ifndef VFX_SPHERICALDECALVERTEX_H
#define VFX_SPHERICALDECALVERTEX_H

#include <xtl.h>
#include <xnamath.h>
#include "cd2/layout.h"

namespace VFX
{
    struct SphericalDecalVertex
    {
        __vector4 Centre_Radius;
        __vector4 UVOffset_Scale;
        union
        {
            struct
            {
                XMDECN4 XAxis;
                XMDECN4 YAxis;
                XMDECN4 ZAxis;
                float Time;
            };
            __vector4 XYZAxis_Time;
        };

        CD2_LAYOUT_CHECKS(SphericalDecalVertex,
            CD2_SIZE(SphericalDecalVertex, 0x30)
            CD2_OFFSET(SphericalDecalVertex, Time, 0x2C))
    };
}

#endif // VFX_SPHERICALDECALVERTEX_H
