// hkMoppBvTreeShape: Havok's bounding volume tree that runs MOPP code; the static environment's shape. STAND-IN: RuffKing's
// and Burn's names, base and layout (0x14 bytes).
#ifndef HAVOK_HKMOPPBVTREESHAPE_H
#define HAVOK_HKMOPPBVTREESHAPE_H

#include "Havok/hkBvTreeShape.h"

class hkMoppCode;

class hkMoppBvTreeShape : public hkBvTreeShape
{
protected:
    const hkMoppCode *m_code; // 0x10

    CD2_LAYOUT_CHECKS(hkMoppBvTreeShape,
        CD2_SIZE(hkMoppBvTreeShape, 0x14)
        CD2_OFFSET(hkMoppBvTreeShape, m_code, 0x10))
};

#endif // HAVOK_HKMOPPBVTREESHAPE_H
