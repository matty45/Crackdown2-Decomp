// rw::math::fpu::Vector3Template: STAND-IN for RenderWare 4's scalar vector (vector3.h in the PDBs of Skate 2 and Spore,
// whose names these are; only what CD2 is seen to use is declared). Evidence in CD2: cNoiseVolumesManager::Initialize
// (0x8279AC30) passes four vectors of two and three floats to NoiseVolumeMesh::Create (0x8279B3B0) by address and reuses
// their stack slots for its second call, which this compiler does only for by-value arguments of a class with a copy
// constructor of its own. D3DXVECTOR3 and XMFLOAT3 have none, and are passed in registers.
#ifndef RW_MATH_FPU_VECTOR3_H
#define RW_MATH_FPU_VECTOR3_H

namespace rw
{
    namespace math
    {
        namespace fpu
        {
            template <class T> class Vector3Template
            {
            public:
                Vector3Template(T xx, T yy, T zz) : x(xx), y(yy), z(zz) {}
                Vector3Template(const Vector3Template &other) : x(other.x), y(other.y), z(other.z) {}

                T x;
                T y;
                T z;
            };

            typedef Vector3Template<float> Vector3;
        }
    }
}

#endif
