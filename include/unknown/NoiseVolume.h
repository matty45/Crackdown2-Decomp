// STAND-IN: descriptive type and member names are ours. Recovered from CD2's
// cNoiseVolumes manager constructor 0x8279a8d0, which initialises 16 of these
// 0x58-byte records at +4, and from the record copy at 0x8279aec0.
// The default initialiser at 0x827993a0 writes the same values in this order.
#ifndef unknown_NoiseVolume_H
#define unknown_NoiseVolume_H

#include "cd2/layout.h"

namespace unknown
{
    struct NoiseVolume
    {
        NoiseVolume(const NoiseVolume &);

        float m_f00;
        float m_f04;
        float m_f08;
        float m_f0C;
        float m_f10;
        float m_f14;
        float m_f18;
        float m_f1C;
        float m_f20;
        float m_f24;
        float m_f28;
        float m_f2C;
        float m_f30;
        int m_n34;
        float m_f38;
        float m_f3C;
        float m_f40;
        float m_f44;
        float m_f48;
        float m_f4C;
        int m_n50;
        int m_n54;

        CD2_LAYOUT_CHECKS(NoiseVolume,
            CD2_SIZE(NoiseVolume, 0x58)
            CD2_OFFSET(NoiseVolume, m_n34, 0x34)
            CD2_OFFSET(NoiseVolume, m_f38, 0x38)
            CD2_OFFSET(NoiseVolume, m_n50, 0x50)
            CD2_OFFSET(NoiseVolume, m_n54, 0x54))
    };
}

#endif
