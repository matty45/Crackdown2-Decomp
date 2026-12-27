// Fun_Runtime::OldVec3: the three-float vector (x, y, z and a pad word; RuffKing's layout and name). Evidence for
// ZeroVec's type: CD2 reads the zero vector at 0x8383A850 only as three floats (+0, +4, +8, over 200 times each,
// never +0xC and never as a __vector4), and its initializer (0x82FD5C3C) stores three floats. RuffKing's ZeroVec is a
// Vec3 and is what its AI::cPedestrianBase constructor reads where CD2's reads 0x8383A850.
// Later controller recovery adds evidence missing from the observation above: ZeroLastControlsVelocity
// (0x8255E510 and 0x82564688) loads the complete 16-byte zero object. Its three-float initializer
// and the existing OldVec3 conversions still match; resolving the global's original type remains open.
#ifndef FUN_RUNTIME_OLDVEC3_H
#define FUN_RUNTIME_OLDVEC3_H

#include "fun_runtime/vec4.h"

namespace Fun_Runtime
{
    class Vec3;

    // NOTE: an 8-byte alignment reproduces cBody::IsUpsideDown's ld/std row copy but moves cCameraSphere's radius
    // and breaks 9 matched functions (verify, 2026-12-07). Kept 4-aligned.
    class OldVec3
    {
    public:
        float x;
        float y;
        float z;
        unsigned int pad;

        // Burn's coldvec3.h declares both inline (its out-of-line copies 0x82C35A00 and 0x82C35A48): the default
        // clears x, y and z, the other stores the three; neither writes the pad word. CD2's ZeroVec and axis
        // initializers store three floats, and Mtx builds its rows with the second (mtx.h).
        OldVec3() : x(0.0f), y(0.0f), z(0.0f) {}
        OldVec3(float xx, float yy, float zz) : x(xx), y(yy), z(zz) {}
        // Ours, as Vec3's: Mtx::SetIdentity (mtx.h) sets its rows through it.
        void Set(float xx, float yy, float zz) { x = xx; y = yy; z = zz; }
        // Burn's inline copy constructor from a vector (its out-of-line copy 0x82C35AB0).
        OldVec3(__vector4 const other) { __stvx(other, this, 0); }
        // Ours: Mtx's copy constructor (0x823CDD98) copies the Vec3 a row accessor returns to the new row as four words.
        OldVec3(const Vec3 &other) { *this = reinterpret_cast<const OldVec3 &>(other); }
        // Burn also has conversion operators to Vec3. CD2 converts through Vec3(const OldVec3 &) instead: returning a
        // member as a Vec3 stores each component before loading the next (GetLastGroundNormal, 0x82564758).
    };

    extern const OldVec3 ZeroVec;
    // RuffKing's constants.cpp defines the axes after ZeroVec, 16 bytes apart. CD2's initializers 0x82FD5C50,
    // 0x82FD5C78 and 0x82FD5CA0 store (1,0,0), (0,1,0) and (0,0,1) as three floats at 0x8383A860/70/80, and
    // cChainGunPrototype's constructor (0x82616EB0) reads XAxis's three floats into a Vec3 (w = 1).
    extern const OldVec3 XAxis;
    extern const OldVec3 ZAxis;
}

#endif // FUN_RUNTIME_OLDVEC3_H
