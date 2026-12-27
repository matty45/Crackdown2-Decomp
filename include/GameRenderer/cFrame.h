// cFrame (Crackdown 2): STAND-IN for the 8-byte frame reference (a clump and a node index). RuffKing declares it
// in the global namespace in GameRenderer/cLODClump.h; names and order from there. CD2's cLightAttachment keeps
// one at 0x18, between its owner (0x14) and its 16-byte-aligned transform (0x20).
#ifndef GAMERENDERER_CFRAME_H
#define GAMERENDERER_CFRAME_H

#include "cd2/layout.h"

namespace Fun_Runtime { class Mtx; }
namespace GameRenderer { class cLODClump; class cClump; }

class cFrame
{
public:
    cFrame(GameRenderer::cLODClump *pLODClump, unsigned char nIndex) : m_pLODClump(pLODClump), m_nIndex(nIndex) {}
    // CD2 inlines the null frame {0, 0xFF}: OnSpawnedAsFragment (0x8272AA20) builds it in a temporary with
    // stw/stb and copies the pair with ld/std.
    cFrame() : m_pLODClump(0), m_nIndex(0xFF) {}
    // RuffKing's inline. CD2 copies the two members one by one where it constructs a frame (0x823C04A0).
    cFrame(const cFrame &OtherFrame) : m_pLODClump(OtherFrame.m_pLODClump), m_nIndex(OtherFrame.m_nIndex) {}
    // RuffKing's inlines; CD2 expands both into cProp's InitAttachedLights (0x8272C058). Defined in
    // GameRenderer/cLODClump.h, which has the clump they read.
    bool IsValid() const;
    const Fun_Runtime::Mtx &RetGameTransform();
    // RuffKing's; CD2 expands it into cProp's AttachVFX (0x822C33E8): the node's transform, then the clump's base matrix.
    Fun_Runtime::Mtx RetWorldSpaceTransform();

private:
    // Ours: the clump of the buffer the game side writes.
    GameRenderer::cClump &RetGameClump() const;

    GameRenderer::cLODClump *m_pLODClump;
    unsigned char m_nIndex;

    CD2_LAYOUT_CHECKS(cFrame,
        CD2_SIZE(cFrame, 0x8)
        CD2_OFFSET(cFrame, m_nIndex, 0x4))
};

// RuffKing's name (cFrame.cpp): the null frame, CD2 0x831F7484.
extern const cFrame cFrame_Invalid;

#endif // GAMERENDERER_CFRAME_H
