// STAND-IN, names ours: one of cNoiseVolumesManager's two meshes at 0x588 (its constructor 0x8279A8D0 zeroes all
// eight words). 0x8279B298 draws one: it binds the first word to stream 0 with a 0x14-byte stride, sets the second as
// the index buffer and draws the fourth word's count of indices as triangles. The manager's destructor (0x8279ABB8)
// expands this destructor for both meshes, the last first.
#ifndef unknown_NoiseVolumeMesh_H
#define unknown_NoiseVolumeMesh_H

#include <xtl.h>
#include "cd2/layout.h"
#include "rw/math/fpu/vector2.h"
#include "rw/math/fpu/vector3.h"

namespace unknown
{
    struct NoiseVolumeMesh
    {
        NoiseVolumeMesh() : m_pVertexBuffer(0), m_pIndexBuffer(0), m_nNumVertices(0), m_nNumIndices(0) {}
        ~NoiseVolumeMesh()
        {
            if (m_pVertexBuffer)
            {
                m_pVertexBuffer->Release();
                m_pVertexBuffer = 0;
            }
            if (m_pIndexBuffer)
            {
                m_pIndexBuffer->Release();
                m_pIndexBuffer = 0;
            }
            m_nNumVertices = 0;
            m_nNumIndices = 0;
        }

        // CD2 0x8279B3B0: a grid of 16 by 16 vertices of the given size around the centre, its texture coordinates
        // running from the one corner to the other. nWinding: which way its triangles face.
        int Create(int nWinding, rw::math::fpu::Vector3 vCentre, rw::math::fpu::Vector2 vSize,
            rw::math::fpu::Vector2 vMinUV, rw::math::fpu::Vector2 vMaxUV);

        D3DVertexBuffer *m_pVertexBuffer;
        D3DIndexBuffer *m_pIndexBuffer;
        unsigned int m_nNumVertices;
        unsigned int m_nNumIndices;

        CD2_LAYOUT_CHECKS(NoiseVolumeMesh,
            CD2_SIZE(NoiseVolumeMesh, 0x10)
            CD2_OFFSET(NoiseVolumeMesh, m_pIndexBuffer, 0x4)
            CD2_OFFSET(NoiseVolumeMesh, m_nNumIndices, 0xC))
    };
}

#endif
