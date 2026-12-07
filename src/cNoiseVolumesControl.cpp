#include "VFX/cNoiseVolumesRestoreDepthShader.h"
#include "VFX/cNoiseVolumesEdgeDetectShader.h"
#include "VFX/cNoiseVolumesFogComposeEdgeShader.h"
#include "VFX/cNoiseVolumesFogComposeShader.h"
#include "VFX/cNoiseVolumesPassThroughShader.h"
#include "VFX/cNoiseVolumes5OctavesShader.h"
#include "VFX/cNoiseVolumes4OctavesShader.h"
#include "VFX/cNoiseVolumes3OctavesShader.h"
#include "VFX/cNoiseVolumes2OctavesShader.h"
#include "VFX/cNoiseVolumes1OctavesShader.h"
#include "rws/classfactory.h"
#include "unknown/cNoiseVolumesControl.h"
#include "unknown/NoiseVolume.h"
#include "unknown/NoiseTextureHeap.h"
#include "unknown/noise_volume_io.h"
#include <stdlib.h>

namespace unknown
{
    const char *cNoiseVolumesControl::RetClassName() const
    {
        return "cNoiseVolumesControl";
    }

    // CD2 0x827993a0. A three-float member written through this inlined helper loads the constant once and
    // stores it three times, and keeps the constant load next to its group; CD2's schedule depends on it.
    inline void InitTriplet(float *p, float a, float b, float c)
    {
        p[0] = a;
        p[1] = b;
        p[2] = c;
    }

    // CD2 0x827993a0: default-initialises a NoiseVolume record. EXACT under --ltcg (the plain build differs only
    // in the LTCG constant anchor), so it belongs in the manifest with "ltcg": true.
    void Ext_827993A0(NoiseVolume *volume)
    {
        InitTriplet(&volume->m_f00, 0.0f, 0.0f, 0.0f);
        InitTriplet(&volume->m_f0C, 10.0f, 10.0f, 10.0f);
        InitTriplet(&volume->m_f18, 1.0f, 1.0f, 1.0f);
        volume->m_f24 = 0.0f;
        volume->m_f28 = 0.1f;
        volume->m_f2C = 2.0f;
        volume->m_f30 = 0.5f;
        volume->m_n34 = 4;
        InitTriplet(&volume->m_f38, 1.0f, 0.0f, 1.0f);
        // CD2's two int stores sit between m_f40 and m_f48; keep that order or the plain schedule moves them
        // after m_f4C.
        volume->m_n50 = 1;
        volume->m_f44 = 1.0f;
        volume->m_n54 = 1;
        volume->m_f48 = 1.0f;
        volume->m_f4C = 1.0f;
    }

    static RWS::CClassFactory::CRegistrar cNoiseVolumesControlRegistrar(
        "cNoiseVolumesControl", cNoiseVolumesControl::MakeNew, 0x1c, false);
}

namespace VFX
{
    cNoiseVolumes1OctavesShader *cNoiseVolumes1OctavesShader::ms_pInstance;

    bool cNoiseVolumes1OctavesShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumes1OctavesShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumes1OctavesShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumes2OctavesShader *cNoiseVolumes2OctavesShader::ms_pInstance;

    bool cNoiseVolumes2OctavesShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumes2OctavesShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumes2OctavesShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumes3OctavesShader *cNoiseVolumes3OctavesShader::ms_pInstance;

    bool cNoiseVolumes3OctavesShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumes3OctavesShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumes3OctavesShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumes4OctavesShader *cNoiseVolumes4OctavesShader::ms_pInstance;

    bool cNoiseVolumes4OctavesShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumes4OctavesShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumes4OctavesShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumes5OctavesShader *cNoiseVolumes5OctavesShader::ms_pInstance;

    bool cNoiseVolumes5OctavesShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumes5OctavesShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumes5OctavesShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumesPassThroughShader *cNoiseVolumesPassThroughShader::ms_pInstance;

    bool cNoiseVolumesPassThroughShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumesPassThroughShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumesPassThroughShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumesFogComposeShader *cNoiseVolumesFogComposeShader::ms_pInstance;

    bool cNoiseVolumesFogComposeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumesFogComposeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumesFogComposeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumesFogComposeEdgeShader *cNoiseVolumesFogComposeEdgeShader::ms_pInstance;

    bool cNoiseVolumesFogComposeEdgeShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumesFogComposeEdgeShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumesFogComposeEdgeShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumesEdgeDetectShader *cNoiseVolumesEdgeDetectShader::ms_pInstance;

    bool cNoiseVolumesEdgeDetectShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumesEdgeDetectShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumesEdgeDetectShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    cNoiseVolumesRestoreDepthShader *cNoiseVolumesRestoreDepthShader::ms_pInstance;

    bool cNoiseVolumesRestoreDepthShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cNoiseVolumesRestoreDepthShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cNoiseVolumesRestoreDepthShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }
}

namespace unknown
{
    NoiseVolume::NoiseVolume(const NoiseVolume &src)
    {
        m_f00 = src.m_f00;
        m_f04 = src.m_f04;
        m_f08 = src.m_f08;
        m_f0C = src.m_f0C;
        m_f10 = src.m_f10;
        m_f14 = src.m_f14;
        m_f18 = src.m_f18;
        m_f1C = src.m_f1C;
        m_f20 = src.m_f20;
        m_f24 = src.m_f24;
        m_f28 = src.m_f28;
        m_f2C = src.m_f2C;
        m_f30 = src.m_f30;
        m_n34 = src.m_n34;
        m_f38 = src.m_f38;
        m_f3C = src.m_f3C;
        m_f40 = src.m_f40;
        m_f44 = src.m_f44;
        m_f48 = src.m_f48;
        m_f4C = src.m_f4C;
        m_n50 = src.m_n50;
        m_n54 = src.m_n54;
    }

    // CD2 0x8279AF78: releases the three noise textures created by 0x8279B080. Names are ours (no reference
    // build has this class). Each block is dropped only when it is the last one in the singleton's list and its
    // page count matches the texture's.
    void cNoiseVolumesManager::TermNoiseTextures()
    {
        NoiseTextureHeap *heap = g_pNoiseTextureHeap;

        if (m_pTexture2)
        {
            if (heap->m_Blocks.back().m_nPages == (m_pTexture2->m_nPages20 & ~0xFFF))
            {
                heap->m_nLastValue = heap->m_Blocks.back().m_nValue;
                heap->m_Blocks.pop_back();
            }
        }
        if (m_pTexture1)
        {
            if (heap->m_Blocks.back().m_nPages == (m_pTexture1->m_nPages20 & ~0xFFF))
            {
                heap->m_nLastValue = heap->m_Blocks.back().m_nValue;
                heap->m_Blocks.pop_back();
            }
        }
        if (m_pTexture0)
        {
            if (heap->m_Blocks.back().m_nPages == (m_pTexture0->m_nPages20 & ~0xFFF))
            {
                heap->m_nLastValue = heap->m_Blocks.back().m_nValue;
                heap->m_Blocks.pop_back();
            }
        }
    }
}

namespace unknown
{
    void ReadNoiseVolume(SaveGame::cLoadStream *stream, NoiseVolume *volume)
    {
        Ext_827993A0(volume);

        unsigned int block[16];
        ReadSwapped(stream, block, 0x40);

        ReadSwapped(stream, &volume->m_f00, 0x0c);
        ReadSwapped(stream, &volume->m_f0C, 0x0c);
        ReadSwapped(stream, &volume->m_f18, 0x0c);

        unsigned int pair[2];
        ReadSwapped(stream, pair, 8);
        ReadSwapped(stream, pair, 8);

        ReadSwapped(stream, &volume->m_f24, 4);

        ReadSwapped(stream, &volume->m_f28, 4);

        ReadSwapped(stream, &volume->m_f2C, 4);

        ReadSwapped(stream, &volume->m_f30, 4);

        ReadSwapped(stream, &volume->m_n34, 4);

        ReadSwapped(stream, &volume->m_f38, 0x0c);

        ReadSwapped(stream, &volume->m_f44, 4);

        ReadSwapped(stream, &volume->m_f48, 4);

        ReadSwapped(stream, &volume->m_n50, 4);

        ReadSwapped(stream, &volume->m_n54, 4);
    }
}

namespace unknown
{
    void Ext_8279BBB8(cNoiseVolumesManager *manager)
    {
        SaveGame::cLoadStream *stream = Ext_82765B88(2, 1, "d:\\VFX\\fog01.dat");
        if (!stream)
            return;

        Ext_82765818(stream, &manager->m_nNoiseSeed, 4);
        Swap32(&manager->m_nNoiseSeed);

        unsigned char noise[0x10000];
        Ext_82765818(stream, noise, 0x10000);

        Ext_82765818(stream, &manager->m_nVolumeCount, 4);
        Swap32(&manager->m_nVolumeCount);

        for (int i = 0; i < manager->m_nVolumeCount; ++i)
            ReadNoiseVolume(stream, &manager->m_Volumes[i]);

        // CD2 consumes one more swapped word before closing the stream; its value is unused.
        int trailer;
        Ext_82765818(stream, &trailer, 4);
        Swap32(&trailer);

        Ext_82765A68(stream, 0);

        Ext_8279BD48(manager, noise);
    }

    void Ext_8279BCC8(cNoiseVolumesManager *manager)
    {
        srand(manager->m_nNoiseSeed);

        unsigned char noise[0x10000];
        for (int i = 0; i < 0x10000; ++i)
            noise[i] = rand() % 255;

        Ext_8279BD48(manager, noise);
    }
}

namespace unknown
{
    static cNoiseVolumesManager *s_pNoiseVolumesManager;

    cNoiseVolumesManager *RetNoiseVolumesManager()
    {
        if (s_pNoiseVolumesManager == 0)
        {
            cNoiseVolumesManager *p = static_cast<cNoiseVolumesManager *>(XCreateHeapBlock(0xAA0));
            if (p != 0)
            {
                s_pNoiseVolumesManager = Ext_8279A8D0(p);
            }
            else
            {
                s_pNoiseVolumesManager = 0;
            }
            Ext_8279AC30();
            return s_pNoiseVolumesManager;
        }
        return s_pNoiseVolumesManager;
    }
}
