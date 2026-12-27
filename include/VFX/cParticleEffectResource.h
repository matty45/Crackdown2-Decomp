// VFX::cParticleEffectResource (Crackdown 2): STAND-IN. RuffKing's class (VFX/ParticleSystem/cParticleEffectResource.h,
// 0x44 bytes), with the members CD2's code touches. CD2's particle-instance destruction (0x8245C7F0) decrements the
// reference count and, when its low 31 bits reach zero, destroys the resource (0x827EDE20, out of line) and frees it, as
// RuffKing's ~cParticleEffectInstance does through Release. CD2's SpawnParticleEffect (0x827EB5F8) reads the rest.
#ifndef VFX_CPARTICLEEFFECTRESOURCE_H
#define VFX_CPARTICLEEFFECTRESOURCE_H

#include "cd2/layout.h"
#include "cd2/memory.h"
#include "VFX/ParticleEffectData.h"

namespace VFX
{
    class cParticleEffectInstance;
    struct ParticleEffectParentPtr;

    class cParticleEffectResource
    {
    private:
        float m_fDefaultPriority;               // 0x0
        PFXResource *m_pData;                   // 0x4
        unsigned char m_unmodelled8[0x1C - 0x8];
        mutable unsigned int m_RefCount;        // 0x1C
        unsigned char m_unmodelled20[0x30 - 0x20];
        unsigned int m_NumNodeBlocks;           // 0x30
        unsigned char m_unmodelled34[0x38 - 0x34];
        unsigned int m_NumReservedParticles;    // 0x38
        int m_ID;                               // 0x3C
        const char *m_pName;                    // 0x40
        ~cParticleEffectResource();
    public:
        // RuffKing's name. It has the body in cParticleEffectResource.cpp (0x8294CB78 there); CD2 has no copy, only the
        // expansion in SpawnParticleEffect, so it is an inline here, defined after cParticleEffectInstance.
        cParticleEffectInstance *CreateInstance(const Fun_Runtime::Mtx *mtx, float priority, ParticleEffectParentPtr *parent);
        // RuffKing's names; CD2 expands them in SpawnParticleEffect and TerminateParticleEffect.
        const ParticleEffectHeader *GetHeader() const { return static_cast<const ParticleEffectHeader *>(m_pData->CPUData); }
        unsigned int GetNumNodeBlocks() const { return m_NumNodeBlocks; }
        void SetID(int nID) { m_ID = nID; }
        unsigned int GetMaxParticles() const
        {
            const ParticleEffectHeader *header = GetHeader();
            return header ? ((m_NumReservedParticles + 1) >> 1) + header->MaxParticleCount : 0;
        }
        void Release() const
        {
            if ((--m_RefCount & 0x7FFFFFFF) == 0)
                delete this;
        }

        CD2_LAYOUT_CHECKS(cParticleEffectResource,
            CD2_SIZE(cParticleEffectResource, 0x44)
            CD2_OFFSET(cParticleEffectResource, m_pData, 0x4)
            CD2_OFFSET(cParticleEffectResource, m_NumNodeBlocks, 0x30)
            CD2_OFFSET(cParticleEffectResource, m_NumReservedParticles, 0x38)
            CD2_OFFSET(cParticleEffectResource, m_ID, 0x3C)
            CD2_OFFSET(cParticleEffectResource, m_RefCount, 0x1C))
    };
}

#endif // VFX_CPARTICLEEFFECTRESOURCE_H
