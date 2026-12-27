// STAND-IN: helper declarations for cNoiseVolumes' stream reader. The names are
// ours; CD2 addresses are embedded in the external names it calls.
#ifndef unknown_NoiseVolumeIO_H
#define unknown_NoiseVolumeIO_H

#include <xtl.h>
#include <xgraphics.h>
#include "cd2/memory.h"
#include "rw/rwstream.h"
#include "unknown/NoiseVolume.h"
#include "unknown/cNoiseVolumesManager.h"

namespace unknown
{
    // 0x82a4e700: CD2's byte-order helper for stream data.
    void EndianSwapData(void *, const void *, XGENDIANTYPE);

    inline void Swap32(void *p) { EndianSwapData(p, p, XGENDIAN_8IN32); }

    template <typename T>
    inline void ReadSwapped(RwStream *stream, T *base, unsigned int bytes)
    {
        T *p = base;
        RwStreamRead(stream, base, bytes);
        for (unsigned int n = bytes / 4; n != 0; --n)
        {
            Swap32(p);
            ++p;
        }
    }

    void ReadNoiseVolume(RwStream *, NoiseVolume *);

    // 0x8279bbb8: loads the fog01.dat seed, noise table and volume records into the manager.
    void Ext_8279BBB8(cNoiseVolumesManager *);
    // 0x8279bcc8: fills the noise texture with random bytes from the manager's seed.
    void Ext_8279BCC8(cNoiseVolumesManager *);
    // 0x8279bd48: builds the 256x256 noise texture from the random bytes.
    void Ext_8279BD48(cNoiseVolumesManager *, const unsigned char *);
    cNoiseVolumesManager *RetNoiseVolumesManager();
}

#endif
