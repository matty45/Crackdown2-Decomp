// GameRenderer::cClumpInfo (Crackdown 2): STAND-IN with RuffKing's names and layout (GameRenderer/cClump.h), which goes on
// after the nodes. CD2's cGameBase::FindPartialNamedFrame (0x823C04A0) reads the node array at +0x24.
#ifndef GAMERENDERER_CCLUMPINFO_H
#define GAMERENDERER_CCLUMPINFO_H

#include "cd2/layout.h"
#include "GameRenderer/cNodeInfo.h"

namespace GameRenderer
{
    class cClumpInfo
    {
    public:
        Fun_Runtime::tAABB m_AABB;                          // 0x0
        unsigned int m_nNumNodes;                           // 0x20
        cNodeInfo *m_pNodes;                                // 0x24

        CD2_LAYOUT_CHECKS(cClumpInfo,
            CD2_OFFSET(cClumpInfo, m_pNodes, 0x24))
    };
}

#endif // GAMERENDERER_CCLUMPINFO_H
