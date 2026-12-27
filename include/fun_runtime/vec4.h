// Fun_Runtime::Vec4: STAND-IN for the 16-byte four-component vector. Burn's Fundamental/vector.h declares it beside
// Vec3: one private __vector4 (m_Vector), no copy constructor of its own, inline X()/Y()/Z()/W() accessors. Its implicit
// copy is the one CD2 makes of a matrix row: two doubleword loads and stores into a stack slot (cBody::IsUpsideDown,
// 0x82684338, through Mtx::GetUp; Mtx(const Mtx &), 0x823CDD98, the same for rows 1..3), where the copies of Vec3 and
// OldVec3 are of four words. Vec3's constructor from a Vec4 (fun_runtime/vec3.h) takes it by value.
#ifndef FUN_RUNTIME_VEC4_H
#define FUN_RUNTIME_VEC4_H

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

namespace Fun_Runtime
{
    class Vec4
    {
    public:
        inline Vec4() {}
        inline Vec4(__vector4 const v) : m_Vector(v) {}
        inline Vec4(float x, float y, float z, float w) { m_Vector.x = x; m_Vector.y = y; m_Vector.z = z; m_Vector.w = w; }
        inline operator __vector4() const { return m_Vector; }
        inline void Set(float x, float y, float z, float w) { m_Vector.x = x; m_Vector.y = y; m_Vector.z = z; m_Vector.w = w; }
        inline void Zero() { m_Vector.x = 0.0f; m_Vector.y = 0.0f; m_Vector.z = 0.0f; m_Vector.w = 0.0f; }
        inline float &X() { return m_Vector.x; }
        inline float &Y() { return m_Vector.y; }
        inline float &Z() { return m_Vector.z; }
        inline float &W() { return m_Vector.w; }
        const float &X() const { return m_Vector.x; }
        const float &Y() const { return m_Vector.y; }
        const float &Z() const { return m_Vector.z; }
        const float &W() const { return m_Vector.w; }
        inline void SetX(float x) { m_Vector.x = x; }
        inline void SetY(float y) { m_Vector.y = y; }
        inline void SetZ(float z) { m_Vector.z = z; }
        inline void SetW(float w) { m_Vector.w = w; }

    private:
        __vector4 m_Vector;
    };
}

#endif // FUN_RUNTIME_VEC4_H
