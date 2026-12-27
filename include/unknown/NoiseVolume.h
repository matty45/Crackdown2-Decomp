// STAND-IN: descriptive type and member names are ours. Recovered from CD2's
// cNoiseVolumes manager constructor 0x8279a8d0, which initialises 16 of these
// 0x58-byte records at +4, and from the record copy at 0x8279aec0.
// SetDefaults (0x827993A0) writes the values the manager's constructor gives each record, twice: once when it
// constructs the array and once in a loop of its own, so the record's constructor calls it.
#ifndef unknown_NoiseVolume_H
#define unknown_NoiseVolume_H

#include "cd2/layout.h"

namespace unknown
{
    // A three-float member written through this inlined helper loads the constant once and stores it three times, and
    // keeps the constant load next to its group; CD2's schedule of SetDefaults depends on it.
    inline void InitTriplet(float *p, float a, float b, float c)
    {
        p[0] = a;
        p[1] = b;
        p[2] = c;
    }

    struct NoiseVolume
    {
        NoiseVolume() { SetDefaults(); }

        // CD2 0x827993A0, expanded four times in the manager's constructor.
        void SetDefaults()
        {
            InitTriplet(&m_f00, 0.0f, 0.0f, 0.0f);
            InitTriplet(&m_f0C, 10.0f, 10.0f, 10.0f);
            InitTriplet(&m_f18, 1.0f, 1.0f, 1.0f);
            m_f24 = 0.0f;
            m_f28 = 0.1f;
            m_f2C = 2.0f;
            m_f30 = 0.5f;
            m_n34 = 4;
            InitTriplet(&m_f38, 1.0f, 0.0f, 1.0f);
            m_f44 = 1.0f;
            m_f48 = 1.0f;
            m_f4C = 1.0f;
            m_n50 = 1;
            m_n54 = 1;
        }

        // CD2 0x8279AEC0; its two callers (0x8279ACAC, 0x827A0A50) assign existing volumes.
        NoiseVolume &operator=(const NoiseVolume &src);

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
