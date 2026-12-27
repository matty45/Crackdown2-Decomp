// Fun_Runtime's free functions on a Vec2 (Burn's names, vector.h). Apart from vec2.h, which every user of a Vec2 parameter
// includes, because LengthSq overloads the Vec3 function: only the file that calls it should see both.
#ifndef FUN_RUNTIME_VEC2_FUNCTIONS_H
#define FUN_RUNTIME_VEC2_FUNCTIONS_H

#include "fun_runtime/vec2.h"

namespace Fun_Runtime
{
    inline float LengthSq(const Vec2 &VecA) { return VecA.X() * VecA.X() + VecA.Y() * VecA.Y(); }
    inline Vec2 operator/(const Vec2 &VecA, float lrValue)
    {
        const float fRecip = 1.0f / lrValue;
        return Vec2(VecA.x * fRecip, VecA.y * fRecip);
    }
}

#endif // FUN_RUNTIME_VEC2_FUNCTIONS_H
