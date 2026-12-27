// GameRenderer::cNodeInfo (Crackdown 2): STAND-IN with RuffKing's names and layout (GameRenderer/cClump.h). CD2's
// cGameBase::FindPartialNamedFrame (0x823C04A0) indexes an array of 112-byte nodes and compares the string at +0x60.
#ifndef GAMERENDERER_CNODEINFO_H
#define GAMERENDERER_CNODEINFO_H

#include "cd2/layout.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/aabb.h"

namespace GameRenderer
{
    class cNodeInfo
    {
    public:
        Fun_Runtime::Mtx m_OrigTransform;                   // 0x0
        Fun_Runtime::tAABB m_AABB;                          // 0x40
        char *name;                                         // 0x60
        unsigned int nHashName;                             // 0x64
        unsigned char m_nNodeIndex;                         // 0x68
        unsigned char m_nParent;                            // 0x69
        unsigned char m_nFirstChild;                        // 0x6A
        unsigned char m_nNextSibling;                       // 0x6B
        unsigned char m_nType;                              // 0x6C
        unsigned char m_nFlags;                             // 0x6D
        unsigned char m_nHandleIndex;                       // 0x6E
        unsigned char m_nCollisionModelIndex;               // 0x6F

        CD2_LAYOUT_CHECKS(cNodeInfo,
            CD2_SIZE(cNodeInfo, 0x70)
            CD2_OFFSET(cNodeInfo, name, 0x60))
    };
}

#endif // GAMERENDERER_CNODEINFO_H
