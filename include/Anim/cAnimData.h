// STAND-IN: Burn's raw-animation/event record; CD2's map carries this value type. Burn's debug name (m_sName) is not in
// CD2: the map's nodes are 0x20 bytes (the constructor 0x824E1410 calls the shared 32-byte node allocation 0x8280B220), with _Isnil at +0x1D (find 0x821DA160).
#ifndef ANIM_CANIMDATA_H
#define ANIM_CANIMDATA_H
#include "Anim/cAnimEventSequence.h"
struct SAnimationCompressed;
namespace Anim
{
    class cAnimData
    {
    public:
        cAnimData();
        const SAnimationCompressed *m_pRawData;
        cAnimEventSequence m_Events;
        CD2_LAYOUT_CHECKS(cAnimData,
            CD2_SIZE(cAnimData, 0xC)
            CD2_OFFSET(cAnimData, m_pRawData, 0)
            CD2_OFFSET(cAnimData, m_Events, 4))
    };
}
#endif
