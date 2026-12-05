// Fun_Runtime::Vec3: 16-byte vector. RuffKing's class wraps a private __vector4 with accessor methods; this stand-in
// exposes the same storage as both the __vector4 and x/y/z/w so code can use either view.
// Verified via Equip::cFlocket (the copy constructor below reproduces CD2's whole-vector copy followed by the
// x, w = 0, y, z stores), VFX::cAmbientVFXSpawner and VEHICLE_CONTROL::cHelicopterController.
#ifndef FUN_RUNTIME_VEC3_H
#define FUN_RUNTIME_VEC3_H

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>
#include "fun_runtime/oldvec3.h"

namespace Fun_Runtime
{
    __declspec(align(16)) class Vec3
    {
    public:
        union
        {
            __vector4 v;
            struct { float x, y, z, w; };
        };

        Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
        // RuffKing/Burn declare this overload; CD2 damage-vector returns set the homogeneous component to one.
        Vec3(float xValue, float yValue, float zValue) : x(xValue), y(yValue), z(zValue), w(1.0f) {}
        void Set(float xValue, float yValue, float zValue) { x = xValue; y = yValue; z = zValue; }
        // RuffKing declares IsEqual(Vec3 const, float const) const; CD2's out-of-line body at 0x82410718 compares
        // three components against a tolerance, and its callers pass the ZeroVec OldVec3 directly.
        bool IsEqual(const OldVec3 &other, float epsilon) const;
        // CD2 ZeroLastControlsVelocity loads the complete typed zero-vector object.
        void Zero() { v = __lvx(&ZeroVec, 0); }
        Vec3 &operator=(const Vec3 &other) { v = other.v; return *this; }
        Vec3(const Vec3 &o) : v(o.v) { x = o.x; w = 0.0f; y = o.y; z = o.z; }
        // RuffKing declares Vec3(const OldVec3 &); w = 1.0 as in RuffKing's Vec3(float, float, float). CD2's
        // AI::cPedestrianBase constructor builds two members from ZeroVec this way: each component read after the
        // previous store (a reference source), then w = 1.0.
        Vec3(const OldVec3 &o) : x(o.x), y(o.y), z(o.z), w(1.0f) {}
    };

    // RuffKing's constants.cpp declares this axis as a Vec3; CD2's cProxMine::vf413 (0x82620EB0) passes the
    // 16-byte object at 0x8383A870 straight to Reorient as a Vec3 const&, so it is not an OldVec3 here.
    extern const Vec3 YAxis;
}

#endif // FUN_RUNTIME_VEC3_H
