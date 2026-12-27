// Fun_Runtime::Vec2: STAND-IN for the 16-byte two-component vector. RuffKing's Fundamental/vector.h declares it after Vec3:
// one private __vector4 and accessors. CD2's cNonGameBase::TestIsWithinRadius (0x82654098) receives one by value as an
// address and reads its two floats at +0 and +4; storage and copy constructor are laid out as Vec3's here (vec3.h).
// CD2's VEHICLE_CONTROL::CRouteData::Vec3ToVec2 (0x82782D70) handles the two floats one by one, where RuffKing's
// already works on the whole vector: it writes them with Set and reads them for LengthSq through accessors that return
// the value. That is why it computes the two squares again for the length (LengthSq has the values in variables of its
// own, the length reads the members), and why both of its loads come before the stores.
#ifndef FUN_RUNTIME_VEC2_H
#define FUN_RUNTIME_VEC2_H

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>
#include <math.h>

namespace Fun_Runtime
{
    __declspec(align(16)) class Vec2
    {
    public:
        union
        {
            __vector4 v;
            struct { float x, y; };
        };

        Vec2(float xValue, float yValue) : x(xValue), y(yValue) {}
        Vec2(const Vec2 &o) : v(o.v) {}
        Vec2 &operator=(const Vec2 &o) { x = o.x; y = o.y; return *this; }
        void Set(float xValue, float yValue) { x = xValue; y = yValue; }
        float X() const { return x; }
        float Y() const { return y; }
    };
}

#endif // FUN_RUNTIME_VEC2_H
