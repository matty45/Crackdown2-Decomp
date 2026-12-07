// VFX::cBeaconExplosionState (Crackdown 2): STAND-IN, name ours. The singleton getter at 0x827DB630
// allocates this 0x20-byte object, installs table 0x821518F0 and initialises +0x10 = 4, +0x14 = 1.
// cBeaconExplosionEffect::Initialize saves +0x10 and OnRemove restores it, so only those two fields are modelled.
#ifndef VFX_CBEACONEXPLOSIONSTATE_H
#define VFX_CBEACONEXPLOSIONSTATE_H

#include "cd2/layout.h"

namespace VFX
{
    class cBeaconExplosionState
    {
    public:
        virtual ~cBeaconExplosionState() {}

        int m_nField4;              // 0x4
        int m_nField8;              // 0x8
        int m_nFieldC;              // 0xC
        int m_nSavedSlotIndex;      // 0x10 (name ours)
        int m_nSavedSlotMode;       // 0x14 (name ours)
        int m_nField18;             // 0x18
        unsigned char m_unmodelled1C[0x20 - 0x1C];

        CD2_LAYOUT_CHECKS(cBeaconExplosionState,
            CD2_SIZE(cBeaconExplosionState, 0x20)
            CD2_OFFSET(cBeaconExplosionState, m_nSavedSlotIndex, 0x10)
            CD2_OFFSET(cBeaconExplosionState, m_nSavedSlotMode, 0x14))
    };
}

#endif // VFX_CBEACONEXPLOSIONSTATE_H
