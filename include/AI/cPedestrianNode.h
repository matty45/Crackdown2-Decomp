// AI::cPedestrianNode (Crackdown 2): STAND-IN from RuffKing's cPedestrianNode.h, whose class ends with the radius and two
// bytes of padding. CD2 keeps the ID of the interesting object near the node there (0x82455B90 stores it at 0xA, 0 to
// clear it); that member and its setter are not in RuffKing's build, so their names are ours.
#ifndef AI_CPEDESTRIANNODE_H
#define AI_CPEDESTRIANNODE_H

#include "AI/cLogicalNode.h"

namespace AI
{
    class cPedestrianNode : public cLogicalNode
    {
    public:
        void SetInterestingObjectID(unsigned short nID) { m_nInterestingObjectID = nID; }

    private:
        unsigned short m_uiRadius;                  // 0x8
        unsigned short m_nInterestingObjectID;      // 0xA

        CD2_LAYOUT_CHECKS(cPedestrianNode,
            CD2_SIZE(cPedestrianNode, 0xC)
            CD2_OFFSET(cPedestrianNode, m_nInterestingObjectID, 0xA))
    };
}

#endif // AI_CPEDESTRIANNODE_H
