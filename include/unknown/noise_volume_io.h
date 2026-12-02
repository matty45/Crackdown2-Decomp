// STAND-IN: helper declarations for cNoiseVolumes' stream reader. The names are
// ours; CD2 addresses are embedded in the external names it calls.
#ifndef unknown_NoiseVolumeIO_H
#define unknown_NoiseVolumeIO_H

#include <xtl.h>
#include <xgraphics.h>
#include "SaveGame/cLoadStream.h"
#include "cd2/memory.h"
#include "unknown/NoiseVolume.h"

namespace unknown
{
    // 0x82765818: reads raw bytes from the save-game stream.
    void Ext_82765818(SaveGame::cLoadStream *, void *, unsigned int);
    // 0x827993a0: default-initialises a NoiseVolume.
    void Ext_827993A0(NoiseVolume *);
    // 0x82a4e700: CD2's byte-order helper for stream data.
    void EndianSwapData(void *, const void *, XGENDIANTYPE);

    inline void Swap32(void *p) { EndianSwapData(p, p, XGENDIAN_8IN32); }

    template <typename T>
    inline void ReadSwapped(SaveGame::cLoadStream *stream, T *base, unsigned int bytes)
    {
        T *p = base;
        Ext_82765818(stream, base, bytes);
        for (unsigned int n = bytes / 4; n != 0; --n)
        {
            Swap32(p);
            ++p;
        }
    }

    void ReadNoiseVolume(SaveGame::cLoadStream *, NoiseVolume *);

    struct cNoiseVolumesManager;
    cNoiseVolumesManager *Ext_8279A8D0(cNoiseVolumesManager *);
    void Ext_8279AC30();
    cNoiseVolumesManager *RetNoiseVolumesManager();
}

#endif
