#include "VFX/cNoiseVolumesShaders.h"
#include "rws/classfactory.h"
#include "unknown/cNoiseVolumesControl.h"
#include "unknown/NoiseVolume.h"
#include "unknown/NoiseTextureHeap.h"
#include "unknown/noise_volume_io.h"
#include <stdlib.h>

namespace unknown
{
    RWS::CAttributeHandler *cNoiseVolumesControl::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cNoiseVolumesControl;
    }

    const char *cNoiseVolumesControl::RetClassName() const
    {
        return "cNoiseVolumesControl";
    }

    static RWS::CClassFactory::CRegistrar cNoiseVolumesControlRegistrar(
        "cNoiseVolumesControl", cNoiseVolumesControl::MakeNew, 0x1c, false);
}

namespace unknown
{
    // CD2 0x8279A8D0.
    cNoiseVolumesManager::cNoiseVolumesManager()
    {
        m_nA94 = 0;
        m_nA9C = 0;
        m_nA98 = 1;
        m_nVolumeCount = 0;
        for (int i = 0; i < 16; ++i)
            m_Volumes[i].SetDefaults();
        m_n5D0 = 0;
        m_pTexture0 = 0;
        m_pTexture2 = 0;
        m_pFogComposeShader = 0;
        m_pRestoreDepthShader = 0;
        m_nNoiseSeed = 0;
        m_n5E0 = 0;
        for (int i = 0; i < 13; ++i)
            m_BlendedVolumes[i].SetDefaults();
        InitTriplet(m_fA5C, 0.0f, 0.0f, 0.0f);
        InitTriplet(m_fA68, 1.0f, 1.0f, 1.0f);
        InitTriplet(m_fA7C, 100.0f, 100.0f, -200.0f);
        m_fA88 = 0.5f;
        m_nA90 = 4;
        m_fA74 = 5.0f;
        m_fA78 = 1000.0f;
    }

    // CD2 0x8279ABB8: the meshes' destructors, then the base's table.
    cNoiseVolumesManager::~cNoiseVolumesManager()
    {
    }

    NoiseVolume &NoiseVolume::operator=(const NoiseVolume &src)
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
        return *this;
    }

    bool cNoiseVolumesManager::Initialize()
    {
        m_nNoiseSeed = 0x77653F;
        Ext_8279BCC8(this);
        m_Volumes[1].m_n50 = 0;
        m_nVolumeCount = 4;
        m_Volumes[0].m_n50 = 1;
        m_Volumes[2].m_n50 = 0;
        m_Volumes[3].m_n50 = 0;
        // CD2 0x83A064AC (name ours): nothing sets it, so the volumes of fog01.dat are not loaded.
        static int s_bLoadVolumes;
        if (s_bLoadVolumes)
            Ext_8279BBB8(this);
        m_BlendedVolumes[0] = m_Volumes[0];
        m_pPassThroughShader = new VFX::cShader_NoiseVolumesPassThrough;
        m_pFogComposeShader = new VFX::cShader_NoiseVolumesFogCompose;
        m_pFogComposeEdgeShader = new VFX::cShader_NoiseVolumesFogComposeEdge;
        m_pEdgeDetectShader = new VFX::cShader_NoiseVolumesEdgeDetect;
        m_pRestoreDepthShader = new VFX::cShader_NoiseVolumesRestoreDepth;
        m_pNoiseShaders[0] = new VFX::cShader_NoiseVolumes1Octaves;
        m_pNoiseShaders[1] = new VFX::cShader_NoiseVolumes2Octaves;
        m_pNoiseShaders[2] = new VFX::cShader_NoiseVolumes3Octaves;
        m_pNoiseShaders[3] = new VFX::cShader_NoiseVolumes4Octaves;
        m_pNoiseShaders[4] = new VFX::cShader_NoiseVolumes5Octaves;
        using rw::math::fpu::Vector2;
        using rw::math::fpu::Vector3;
        if (!m_Meshes[0].Create(0, Vector3(0.0f, 0.0f, 0.0f), Vector2(2.0f, 1.0f), Vector2(0.0f, 0.0f),
                Vector2(1.0f, 1.0f)))
            return false;
        return m_Meshes[1].Create(1, Vector3(0.0f, 0.0f, 0.0f), Vector2(2.0f, 2.0f), Vector2(0.0f, 0.0f),
                   Vector2(1.0f, 1.0f)) != 0;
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
    void ReadNoiseVolume(RwStream *stream, NoiseVolume *volume)
    {
        volume->SetDefaults();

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
        RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, "d:\\VFX\\fog01.dat");
        if (!stream)
            return;

        RwStreamRead(stream, &manager->m_nNoiseSeed, 4);
        Swap32(&manager->m_nNoiseSeed);

        unsigned char noise[0x10000];
        RwStreamRead(stream, noise, 0x10000);

        RwStreamRead(stream, &manager->m_nVolumeCount, 4);
        Swap32(&manager->m_nVolumeCount);

        for (int i = 0; i < manager->m_nVolumeCount; ++i)
            ReadNoiseVolume(stream, &manager->m_Volumes[i]);

        // CD2 consumes one more swapped word before closing the stream; its value is unused.
        int trailer;
        RwStreamRead(stream, &trailer, 4);
        Swap32(&trailer);

        RwStreamClose(stream, 0);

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
            s_pNoiseVolumesManager = new cNoiseVolumesManager;
            s_pNoiseVolumesManager->Initialize();
        }
        return s_pNoiseVolumesManager;
    }

    // Forced inline: CD2's deleting destructor (0x8279DA50) contains this body (ordinary inline leaves a call to a
    // separate destructor). CD2 calls RetNoiseVolumesManager first and then tests the singleton itself, not the
    // returned pointer.
    __forceinline cNoiseVolumesControl::~cNoiseVolumesControl()
    {
        RetNoiseVolumesManager();
        if (s_pNoiseVolumesManager)
        {
            delete s_pNoiseVolumesManager;
            s_pNoiseVolumesManager = 0;
        }
        UnLinkMsg(RWS::iMsgRunningTick);
    }
}
