// Fun_Runtime::Vec3: 16-byte vector. RuffKing's class wraps a private __vector4 with accessor methods; this stand-in
// exposes the same storage as both the __vector4 and x/y/z/w so code can use either view.
// Verified via VFX::cAmbientVFXSpawner and VEHICLE_CONTROL::cHelicopterController. The copy constructor
// copies the four floats as a structure, the assignment the whole vector with one load and store.
#ifndef FUN_RUNTIME_VEC3_H
#define FUN_RUNTIME_VEC3_H

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>
#include <math.h>
#include <xtl.h>
#include <xnamath.h>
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
            struct tFloats { float m_fValues[4]; } m_Floats;
        };

        Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
        // RuffKing's inline conversion constructor (vector.h); a Vec3 built
        // from a __vector4 performs the compiler's 16-byte copy.
        Vec3(__vector4 const value) : v(value) {}
        operator __vector4() const { return v; }
        // RuffKing/Burn declare this overload; CD2 damage-vector returns set the homogeneous component to one.
        Vec3(float xValue, float yValue, float zValue) : x(xValue), y(yValue), z(zValue), w(1.0f) {}
        // RuffKing/Burn declare it. CD2's cSucknBlowGunPrototype constructor (0x82639B18) stores one value to x, y and z of
        // each temporary it assigns, and leaves w alone. Explicit is ours.
        explicit Vec3(float fValue) : x(fValue), y(fValue), z(fValue) {}
        void Set(float xValue, float yValue, float zValue) { x = xValue; y = yValue; z = zValue; }
        // RuffKing declares IsEqual(Vec3 const, float const) const; CD2's out-of-line body at 0x82410718 compares
        // three components against a tolerance, and its callers pass the ZeroVec OldVec3 directly.
        bool IsEqual(const OldVec3 &other, float epsilon) const;
        // RuffKing's name; CD2 expands it in NPCBehaviour::GetReactResupplyPoint (0x824A8AB8).
        bool IsZero() const { return x == ZeroVec.x && y == ZeroVec.y && z == ZeroVec.z; }
        // Ours: the vector as the replication functions take it, w cleared. CD2's cFlocket (0x826268A0, 0x82626938) and
        // cDynamicPickup (0x8270B0B0) copy it whole, then store x, w = 0, y and z.
        void GetReplicatedVector(__vector4 &vResult) const
        {
            vResult = v;
            vResult.x = x;
            vResult.w = 0.0f;
            vResult.y = y;
            vResult.z = z;
        }
        // RuffKing's name (vector.h). CD2 expands it in cSucknBlowGun::GetAimDirection (0x82636868): one
        // Newton-Raphson step on the reciprocal square-root estimate, and the zero length kept for a zero vector.
        __forceinline void Normalize();
        Vec3 operator+(const Vec3 &VecB) const;
        Vec3 operator-(const Vec3 &VecB) const;
        Vec3 operator*(float fValue) const;
        // CD2 ZeroLastControlsVelocity loads the complete typed zero-vector object.
        void Zero() { v = __lvx(&ZeroVec, 0); }
        Vec3 &operator=(const Vec3 &other) { v = other; return *this; }
        // User-declared, because CD2 passes a Vec3 argument by address. It copies the four floats as a structure, like
        // the base-class copy of the XDK's XMFLOAT4A: four word loads and stores into a caller's return slot
        // (cPickupBase::RetPosition, 0x827090F0), two doubleword ones between stack slots.
        Vec3(const Vec3 &o) { m_Floats = o.m_Floats; }
        // RuffKing declares Vec3(const OldVec3 &); w = 1.0 as in RuffKing's Vec3(float, float, float). CD2's
        // AI::cPedestrianBase constructor builds two members from ZeroVec this way: each component read after the
        // previous store (a reference source), then w = 1.0.
        Vec3(const OldVec3 &o) : x(o.x), y(o.y), z(o.z), w(1.0f) {}
        // Ours: from a Vec4 taken by value. Mtx's accessors return a row this way: expanded, the row reaches the caller's
        // stack slot with the Vec4's two doubleword loads and stores (cBody::IsUpsideDown, 0x82684338); out of line
        // (Mtx::GetAt, 0x823CF268) only this copy of four words is left.
        explicit Vec3(Vec4 const other) { m_Floats = reinterpret_cast<const Vec3 &>(other).m_Floats; }
    };

    // RuffKing's name (its inline takes the vector by value); CD2 expands it in cNonGameBase::RetSpeedSquared
    // (0x823CBEF8), which loads the vector whole through the reference it was given.
    inline float LengthSq(const Vec3 &VecA)
    {
        const __vector4 vLengthSq = __vmsum3fp(VecA, VecA);
        return vLengthSq.x;
    }

    // Burn's name (Fundamental/maths.h; here because every object that includes our maths.h gets its constants).
    inline float Sqrt(const float InX)
    {
        const float fResult = sqrtf(InX);
        return fResult;
    }

    // RuffKing's name; CD2 stores the dot product, then takes the square root of its first float. cGrappler's unoptimized
    // TickPullObject (0x826331C0) calls it and still reserves a stack slot for each local of the two functions in it.
    inline float Length(const Vec3 &VecA)
    {
        return Sqrt(LengthSq(VecA));
    }

    // CD2's unoptimized copies (cGrappler::TickPullOwner, 0x82632D88) hold every local of the XDK's inline in its own
    // stack slot, so the body is that function, expanded in place although nothing else inline is there.
    __forceinline void Vec3::Normalize()
    {
        v = XMVector3Normalize(v);
    }

    // Members, where the later reference builds have free functions: cGrappler's unoptimized calls (0x82632510) load this
    // last, after the address of the result, as only a member function's call does. CD2 computes into a __vector4 and copies
    // that temporary out as a Vec3 through the copy constructor: `Slot(vA + vB)` copies a stack slot onto itself
    // (0x8255E538, 0x825646B0), where an operator that returned a Vec3 built from the __vector4 would store it in place.
    inline Vec3 Vec3::operator+(const Vec3 &VecB) const
    {
        return reinterpret_cast<const Vec3 &>(__vaddfp(*this, VecB));
    }
    inline Vec3 Vec3::operator-(const Vec3 &VecB) const
    {
        return reinterpret_cast<const Vec3 &>(__vsubfp(*this, VecB));
    }
    // Both take the scalar by value: CD2's copies out of line (0x822AE6A8 and 0x823D5880) get it in f1 and store it to
    // its own parameter slot, which they load with lvlx.
    inline Vec3 Vec3::operator*(float fValue) const
    {
        const __vector4 vResult = static_cast<__vector4>(*this) * fValue;
        const Vec3 vReturn = reinterpret_cast<const Vec3 &>(vResult);
        return vReturn;
    }
    // Behind float * Vec3: CD2 passes the scalar on by value through a function expanded in place, then by reference. In
    // cGrappler's unoptimized code (TickPullOwner 0x82632D88, TickPullObject 0x826331C0) a called inline function reserves
    // its stack slots in the caller, and ends with one word for each scalar that a function expanded in it takes by value
    // from memory: three for float * Vec3, one for the Vec3 * float above. The names of both functions are ours.
    inline Vec3 Multiply(const Vec3 &VecA, const float &lrValue)
    {
        const __vector4 vResult = static_cast<__vector4>(VecA) * lrValue;
        const Vec3 vReturn = reinterpret_cast<const Vec3 &>(vResult);
        return vReturn;
    }
    __forceinline Vec3 Scale(const Vec3 &VecA, float fValue)
    {
        const Vec3 vReturn = Multiply(VecA, fValue);
        return vReturn;
    }
    inline Vec3 operator*(float fValue, const Vec3 &VecA)
    {
        return Scale(VecA, fValue);
    }

    inline Vec3 &operator+=(Vec3 &VecA, const Vec3 &VecB)
    {
        VecA.v = __vaddfp(VecA, VecB);
        return VecA;
    }
    // The scalar goes through a vector of its own: CD2 stores it to an aligned stack slot and loads that whole
    // (cSucknBlowGun::UpdatePulseTarget, 0x82638EA0), where operator* above loads it from its own address.
    inline Vec3 &operator*=(Vec3 &VecA, const float &lrValue)
    {
        __vector4 vValue;
        vValue.x = lrValue;
        VecA.v = __vmulfp(VecA, __vspltw(vValue, 0));
        return VecA;
    }

    // RuffKing's name; CD2 expands it in Vec3ToRotMtx (0x8226D990) and keeps a copy at 0x823E7508. The body is the XDK's
    // function: both vectors are loaded before the first permutation, as its by-value parameters are, and cGrappler's
    // unoptimized SpawnBolt (0x82633FF0) reserves the stack slots of its locals.
    inline Vec3 CrossProduct(const Vec3 &VecA, const Vec3 &VecB)
    {
        const __vector4 vResult = XMVector3Cross(VecA.v, VecB.v);
        return vResult;
    }

    // RuffKing's constants.cpp declares this axis as a Vec3; CD2's cProxMine::vf413 (0x82620EB0) passes the
    // 16-byte object at 0x8383A870 straight to Reorient as a Vec3 const&, so it is not an OldVec3 here.
    extern const Vec3 YAxis;
}

#endif // FUN_RUNTIME_VEC3_H
