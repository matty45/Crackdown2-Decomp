// AI::cLogicalGraph (Crackdown 2): STAND-IN from RuffKing's cLogicalGraph.h: the graph's Kynapse data and the index of its
// nodes, at RuffKing's offsets, which CD2's 0x82455B90 reads (0, 4 and the index's first element pointer at 0xC). The
// vectors after the index are not modelled.
#ifndef AI_CLOGICALGRAPH_H
#define AI_CLOGICALGRAPH_H

#include "cd2/layout.h"
#include "fun_runtime/vector.h"
#include "AI/cLogicalNode.h"

namespace Kaim
{
    class CSpatialGraph;
    class CFindNearestData;
}

namespace AI
{
    class cLogicalGraph
    {
    public:
        // RuffKing's names; expanded in CD2.
        Kaim::CSpatialGraph *RetSpatialGraph() const { return m_pSpatialGraph; }
        Kaim::CFindNearestData *RetFindNearestData() const { return m_pFindNearestData; }
        cLogicalNode *RetNode(unsigned int uiIndex) { return m_vNodeIndex[uiIndex]; }

    private:
        Kaim::CSpatialGraph *m_pSpatialGraph;               // 0x00
        Kaim::CFindNearestData *m_pFindNearestData;         // 0x04
        // RuffKing's is a cVector. CD2 indexes it as the SDK's vector does (the element pointer is loaded after the index,
        // 0x82455C8C), not through cVector's operator[], so it is declared as the SDK's here.
        std::vector<cLogicalNode *, Fun_Runtime::cAllocator<cLogicalNode *> > m_vNodeIndex; // 0x08

        CD2_LAYOUT_CHECKS(cLogicalGraph,
            CD2_OFFSET(cLogicalGraph, m_pFindNearestData, 0x04)
            CD2_OFFSET(cLogicalGraph, m_vNodeIndex, 0x08))
    };
}

#endif // AI_CLOGICALGRAPH_H
