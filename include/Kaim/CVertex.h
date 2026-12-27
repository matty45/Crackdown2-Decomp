// Kaim::CVertex (Crackdown 2): STAND-IN from RuffKing's kyspatialgraph.inl. CD2's inline CSpatialGraph::GetVertex
// (expanded in 0x82455B90) steps 20 bytes a vertex and compares the word at 0 with -1.
#ifndef KAIM_CVERTEX_H
#define KAIM_CVERTEX_H

#include "cd2/layout.h"
#include "Kaim/CVector.h"

namespace Kaim
{
    class CSpatialGraph;

    class CVertex
    {
    public:
        unsigned int GetId() const { return m_id; }

    private:
        unsigned int m_id;          // 0x00
        CVector m_position;         // 0x04
        CSpatialGraph *m_graph;     // 0x10

        CD2_LAYOUT_CHECKS(CVertex,
            CD2_SIZE(CVertex, 0x14))
    };
}

#endif // KAIM_CVERTEX_H
