// rw::math::fpu::Vector2Template: STAND-IN for RenderWare 4's scalar vector (vector2.h in the PDBs of Skate 2 and Spore,
// whose names these are; only what CD2 is seen to use is declared). Evidence in CD2: cNoiseVolumesManager::Initialize
// (0x8279AC30) passes four vectors of two and three floats to NoiseVolumeMesh::Create (0x8279B3B0) by address and reuses
// their stack slots for its second call, which this compiler does only for by-value arguments of a class with a copy
// constructor of its own. D3DXVECTOR2 and XMFLOAT2 have none, and are passed in registers.
#ifndef RW_MATH_FPU_VECTOR2_H
#define RW_MATH_FPU_VECTOR2_H

namespace rw
{
    namespace math
    {
        namespace fpu
        {
            template <class T> class Vector2Template
            {
            public:
                Vector2Template(T xx, T yy) : x(xx), y(yy) {}
                Vector2Template(const Vector2Template &other) : x(other.x), y(other.y) {}

                T x;
                T y;
            };

            typedef Vector2Template<float> Vector2;
        }
    }
}

#endif
