// Kaim::CSpatialGraph (Crackdown 2): STAND-IN from RuffKing's kyspatialgraph.inl; only the prefix that CD2's inline
// GetVertex (expanded in 0x82455B90) reads is modelled: the vertex count at 0xC and the vertices at 0x18.
#ifndef KAIM_CSPATIALGRAPH_H
#define KAIM_CSPATIALGRAPH_H

#include "cd2/layout.h"
#include "Kaim/CObject.h"
#include "Kaim/CVertex.h"

namespace Kaim
{
    class CSpatialGraph : public CObject
    {
    public:
        // RuffKing 0x82317F88: a deleted vertex has the ID -1.
        CVertex *GetVertex(unsigned int id) const
        {
            if (id >= m_lastVertexId)
                return 0;
            return m_vertices[id].GetId() != 0xFFFFFFFF ? &m_vertices[id] : 0;
        }

    protected:
        unsigned int m_optionalDataMask;    // 0x04
        float m_coverageDist;               // 0x08
        unsigned int m_lastVertexId;        // 0x0C
        unsigned int m_vertexSize;          // 0x10
        unsigned int m_vertexCount;         // 0x14
        CVertex *m_vertices;                // 0x18

        CD2_LAYOUT_CHECKS(CSpatialGraph,
            CD2_OFFSET(CSpatialGraph, m_lastVertexId, 0x0C)
            CD2_OFFSET(CSpatialGraph, m_vertices, 0x18))
    };
}

#endif // KAIM_CSPATIALGRAPH_H
