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
#include "unknown/noise_volume_io.h"
#include <stdlib.h>

namespace unknown
{
    const char *cNoiseVolumesControl::RetClassName() const
    {
        return "cNoiseVolumesControl";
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
