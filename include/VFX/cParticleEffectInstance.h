// VFX::cParticleEffectInstance (Crackdown 2): STAND-IN. RuffKing's layout (VFX/ParticleSystem/cParticleEffectInstance.h,
// 0x130 bytes); only the members CD2's inlined code touches are modelled, at RuffKing's offsets. About a hundred CD2
// functions (most of them destructors: cGrenade's 0x8261E460, cCWWeapon's 0x82256348) expand the same sequence on an
// instance they own: StopEmitters (status flag 0x10 at +0x74, spawn-rate modifier +0x58 = CONST_FLOAT_0, read from
// cAgencyTowerSegmentMission's g_GlobalConstants copy 0x830B7F30, the object that holds these COMDATs), SetAsOrphan
// (when the parent pointer at +0x84 is set and the instance is not yet an orphan, link it at the head of
// ms_pOrphanRoot, 0x838012F0, through +0x120/+0x124) and Release (decrement the count at +0x70; at zero, call
// 0x8245C7F0, which unlinks the orphan, frees the nodes and the instance). RuffKing has StopEmitters, SetAsOrphan and
// Release; its Release deletes the instance, its SetAsOrphan calls DoSetAsOrphan out of line.
#ifndef VFX_CPARTICLEEFFECTINSTANCE_H
#define VFX_CPARTICLEEFFECTINSTANCE_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "VFX/cParticleEffectParent.h"
#include "VFX/cParticleEffectResource.h"
#include "VFX/cParticleEffectManager.h"

namespace VFX
{
    class cParticleEffectInstance
    {
    private:
        // RuffKing's name and offset; cPickupBase::SetPosition (0x8270A460) copies it from the instance's address.
        Fun_Runtime::Mtx m_Matrix;                      // 0x0
        const cParticleEffectResource *m_pResource;     // 0x40
        unsigned char m_unmodelled44[0x58 - 0x44];
        float m_SpawnRateMod;                           // 0x58
        // RuffKing names; CD2's FadeInOut (0x82618F30) expands SetAllAlpha over 0x5C/0x60/0x64.
        float m_Alpha;                                  // 0x5C
        float m_MaxAlpha;                               // 0x60
        float m_LightBrightness;                        // 0x64
        unsigned char m_unmodelled68[0x70 - 0x68];
        unsigned int m_RefCount;                        // 0x70
        unsigned int m_StatusFlags;                     // 0x74
        unsigned char m_unmodelled78[0x80 - 0x78];
        cParticleEffectParent m_Parent;                 // 0x80
        cParticleEffectInstance **m_ppPrevOrphan;       // 0x120
        cParticleEffectInstance *m_pNextOrphan;         // 0x124
        unsigned char m_unmodelled128[0x130 - 0x128];
        static cParticleEffectInstance *ms_pOrphanRoot;
        // RuffKing's destructor (0x8293F2F8 there) without its assert. CD2 has no separate copy: its body is expanded
        // in the instance's deletion (0x8245C7F0), which Release calls.
        __forceinline ~cParticleEffectInstance()
        {
            if (m_ppPrevOrphan)
            {
                if (m_pNextOrphan)
                    m_pNextOrphan->m_ppPrevOrphan = m_ppPrevOrphan;
                *m_ppPrevOrphan = m_pNextOrphan;
            }
            FreeNodes();
            m_pResource->Release();
        }
        void FreeNodes();                               // CD2 0x822BB700
        // CD2 0x8245C7F0: unlinks the orphan, frees the nodes and the instance. RuffKing names this Terminate.
        void Terminate();
        void DoSetAsOrphan()
        {
            if (!m_ppPrevOrphan)
            {
                m_pNextOrphan = ms_pOrphanRoot;
                if (m_pNextOrphan)
                    m_pNextOrphan->m_ppPrevOrphan = &m_pNextOrphan;
                m_ppPrevOrphan = &ms_pOrphanRoot;
                ms_pOrphanRoot = this;
            }
        }
    public:
        // RuffKing's names. SetMatrix is inline there (its out-of-line copy 0x823AB668); CD2 calls 0x824610F8 with the
        // instance and the matrix's address.
        const Fun_Runtime::Mtx &GetMatrix() const { return m_Matrix; }
        void SetMatrix(const Fun_Runtime::Mtx *mtx);
        // RuffKing/Burn name; CD2 0x8245D410 (cProxMine::Unstick passes 0.2f and true).
        void FadeOut(float fTime, bool fade_lights);
        void Release()
        {
            if (--m_RefCount == 0)
                Terminate();
        }
        void StopEmitters()
        {
            m_SpawnRateMod = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
            m_StatusFlags |= 0x10;
        }
        unsigned int GetStatusFlags() const { return m_StatusFlags; }
        bool HasParent() const { return m_Parent.HasParent(); }
        void SetAsOrphan()
        {
            if (HasParent())
                DoSetAsOrphan();
        }
        // RuffKing's (DoParentDeleted is private and out of line there, 0x8293E828). CD2 expands both in the
        // transforming vehicles' destructors (0x826AB7C0, 0x826B2010): the first orphan of the deleted parent is
        // terminated.
        static void ParentDeleted(const ParticleEffectParentPtr &parent)
        {
            DoParentDeleted(parent);
        }
    private:
        static void DoParentDeleted(const ParticleEffectParentPtr &parent)
        {
            for (cParticleEffectInstance *pInstance = ms_pOrphanRoot; pInstance; pInstance = pInstance->m_pNextOrphan)
            {
                if (pInstance->m_Parent.CompareParent(parent))
                {
                    g_pParticleEffectManager->TerminateParticleEffect(pInstance);
                    return;
                }
            }
        }
    public:

        CD2_LAYOUT_CHECKS(cParticleEffectInstance,
            CD2_SIZE(cParticleEffectInstance, 0x130)
            CD2_OFFSET(cParticleEffectInstance, m_Matrix, 0x0)
            CD2_OFFSET(cParticleEffectInstance, m_pResource, 0x40)
            CD2_OFFSET(cParticleEffectInstance, m_SpawnRateMod, 0x58)
            CD2_OFFSET(cParticleEffectInstance, m_Alpha, 0x5C)
            CD2_OFFSET(cParticleEffectInstance, m_MaxAlpha, 0x60)
            CD2_OFFSET(cParticleEffectInstance, m_LightBrightness, 0x64)
            CD2_OFFSET(cParticleEffectInstance, m_RefCount, 0x70)
            CD2_OFFSET(cParticleEffectInstance, m_StatusFlags, 0x74)
            CD2_OFFSET(cParticleEffectInstance, m_Parent, 0x80)
            CD2_OFFSET(cParticleEffectInstance, m_ppPrevOrphan, 0x120)
            CD2_OFFSET(cParticleEffectInstance, m_pNextOrphan, 0x124))
    };
}

#endif // VFX_CPARTICLEEFFECTINSTANCE_H
