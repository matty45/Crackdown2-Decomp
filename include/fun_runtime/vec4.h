// Fun_Runtime::Vec4: STAND-IN for the 16-byte four-component vector. Burn's Fundamental/vector.h declares it beside
// Vec3: one private __vector4 (m_Vector), no copy constructor of its own, inline X()/Y()/Z()/W() accessors. Its implicit
// copy is the one CD2 makes of a matrix row: two doubleword loads and stores into a stack slot (cBody::IsUpsideDown,
// 0x82684338, through Mtx::GetUp; Mtx(const Mtx &), 0x823CDD98, the same for rows 1..3), where Vec3's copy
// constructor (fun_runtime/vec3.h) stores the components one by one and OldVec3's copies words.
#ifndef FUN_RUNTIME_VEC4_H
#define FUN_RUNTIME_VEC4_H

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

namespace Fun_Runtime
{
    class Vec4
    {
    public:
        const float &X() const { return m_Vector.x; }
        const float &Y() const { return m_Vector.y; }
        const float &Z() const { return m_Vector.z; }
        const float &W() const { return m_Vector.w; }

    private:
        __vector4 m_Vector;
    };
}

#endif // FUN_RUNTIME_VEC4_H
