// RuffKing's Physics/PhysicsConversions.h: conversions between the engine's and Havok's types. RuffKing's are plain
// static functions, which CD2's link-time code generation expands into every caller seen so far; they are inline here so
// that a plain build expands them too.
#ifndef PHYSICS_PHYSICSCONVERSIONS_H
#define PHYSICS_PHYSICSCONVERSIONS_H

#include "Havok/hkVector4.h"
#include "fun_runtime/vec3.h"

// CD2 0x82209A98 (cDynamicBody::ForceAngularVelocity) builds the vector from the three floats, w = 0, and copies it whole.
static inline hkVector4 &Vec3TohkVector4(const Fun_Runtime::Vec3 &in, hkVector4 &out)
{
    out = hkVector4(in.x, in.y, in.z);
    return out;
}

// CD2's cRayCast::FillInResults (0x82274678) loads three floats from the Havok vector, stores them and leaves w alone.
static inline Fun_Runtime::Vec3 &hkVector4ToVec3(const hkVector4 &in, Fun_Runtime::Vec3 &out)
{
    out.Set(in(0), in(1), in(2));
    return out;
}

#endif // PHYSICS_PHYSICSCONVERSIONS_H
