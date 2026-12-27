// AI::cLogicalNode (Crackdown 2): STAND-IN from RuffKing's cLogicalNode.h: the vptr and the flags, whose low three bits
// are the type. CD2 compares them with 2 (0x82455B90, the pedestrian nodes near an interesting object), 3, 5 and 6.
#ifndef AI_CLOGICALNODE_H
#define AI_CLOGICALNODE_H

#include "cd2/layout.h"

namespace AI
{
    class cAIFileIO;

    class cLogicalNode
    {
    public:
        enum Type
        {
            TYPE_CHARACTER_JUMP_NODE = 0,
            TYPE_JUNCTION_NODE,
            TYPE_PEDESTRIAN_NODE,
            TYPE_ROAD_NODE,
            TYPE_VEHICLE_JUMP_NODE,
            TYPE_SLIP_ROAD_NODE,
            TYPE_CONNECTION_NODE,
            TYPE_FREAK_NODE,
            TYPE_COUNT
        };

        virtual void LoadFromBinary(cAIFileIO *pFile); // RuffKing's; its slots around this one are not checked against CD2
        Type RetType() const { return static_cast<Type>(m_uiFlags & 7); }

    protected:
        unsigned int m_uiFlags; // 0x4

        CD2_LAYOUT_CHECKS(cLogicalNode,
            CD2_SIZE(cLogicalNode, 0x8)
            CD2_OFFSET(cLogicalNode, m_uiFlags, 0x4))
    };
}

#endif // AI_CLOGICALNODE_H
