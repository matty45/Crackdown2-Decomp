// VFX::cParticleEffectDataStream (Crackdown 2): RuffKing's class, one pointer into an effect's data. CD2's
// SpawnParticleEffect (0x827EB5F8) builds one on its stack from the resource's CPU data and passes its address to the
// instance's constructor (0x827DE738).
#ifndef VFX_CPARTICLEEFFECTDATASTREAM_H
#define VFX_CPARTICLEEFFECTDATASTREAM_H

namespace VFX
{
    class cParticleEffectDataStream
    {
    private:
        unsigned char *m_pData; // 0x0
    public:
        cParticleEffectDataStream(void *pData) : m_pData(static_cast<unsigned char *>(pData)) {}
    };
}

#endif // VFX_CPARTICLEEFFECTDATASTREAM_H
