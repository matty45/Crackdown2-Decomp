// VFX::cParticleEffectInstance (Crackdown 2): STAND-IN. RuffKing's layout (VFX/ParticleSystem/cParticleEffectInstance.h,
// 0x130 bytes); only the members CD2's inlined code touches are modelled, at RuffKing's offsets. About a hundred CD2
// functions (most of them destructors: cGrenade's 0x8261E460, cCWWeapon's 0x82256348) expand the same sequence on an
// instance they own: StopEmitters (status flag 0x10 at +0x74, spawn-rate modifier +0x58 = CONST_FLOAT_0, read from
// cAgencyTowerSegmentMission's g_GlobalConstants copy 0x830B7F30, the object that holds these COMDATs), SetAsOrphan
// (when the parent pointer at +0x84 is set and the instance is not yet an orphan, link it at the head of
// ms_pOrphanRoot, 0x838012F0, through +0x120/+0x124) and Release (decrement the count at +0x70; at zero, call
// 0x8245C7F0, the deleting destructor, which unlinks the orphan and frees the nodes). RuffKing has StopEmitters,
// SetAsOrphan and Release; its Release deletes the instance, its SetAsOrphan calls DoSetAsOrphan out of line.
#ifndef VFX_CPARTICLEEFFECTINSTANCE_H
#define VFX_CPARTICLEEFFECTINSTANCE_H

#include <xtl.h>
#include <xnamath.h>
#include <float.h>
#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "VFX/cParticleEffectParent.h"
#include "VFX/cParticleEffectResource.h"
#include "VFX/cParticleEffectManager.h"
#include "VFX/cParticleEffectDataStream.h"

// How an owner gives up its effect; the second one also ends it at once. The names are ours. That CD2 has a macro here is
// inferred from its two forms of the same sequence: 97 functions expand SetAsOrphan behind one test of the pointer, 52
// call it (0x8245C7A8), among them functions that hold nothing else (0x8227DE58, 0x8248AC88). The inliner counts a call
// behind two tests as half as frequent as behind one and then leaves this callee out of line, although the optimizer drops
// the second test: those owners test the pointer themselves in front of the macro's test. A function of this size would
// not be expanded at CD2's threshold, and one that takes the pointer by reference makes the owner store its address.
#define RELEASE_PARTICLE_EFFECT(pInstance)                                              \
    {                                                                                   \
        if (pInstance)                                                                  \
        {                                                                               \
            pInstance->StopEmitters();                                                  \
            pInstance->SetAsOrphan();                                                   \
            pInstance->Release();                                                       \
            pInstance = 0;                                                              \
        }                                                                               \
    }

#define TERMINATE_PARTICLE_EFFECT(pInstance)                                            \
    {                                                                                   \
        if (pInstance)                                                                  \
        {                                                                               \
            pInstance->StopEmitters();                                                  \
            pInstance->SetAsOrphan();                                                   \
            VFX::g_pParticleEffectManager->TerminateParticleEffect(pInstance);          \
            pInstance->Release();                                                       \
            pInstance = 0;                                                              \
        }                                                                               \
    }

namespace VFX
{
    class cParticleEffectInstance
    {

    private:
        // RuffKing's name, type and offset; cPickupBase::SetPosition (0x8270A460) copies it from the instance's address.
        // SetMatrix (0x824610F8) builds a whole XMMATRIX before it stores the first row.
        XMMATRIX m_Matrix;                              // 0x0
        const cParticleEffectResource *m_pResource;     // 0x40
        unsigned char m_unmodelled44[0x50 - 0x44];
        float m_Priority;                               // 0x50
        unsigned char m_unmodelled54[0x58 - 0x54];
        float m_SpawnRateMod;                           // 0x58
        // RuffKing names; CD2's FadeInOut (0x82618F30) expands SetAllAlpha over 0x5C/0x60/0x64.
        float m_Alpha;                                  // 0x5C
        float m_MaxAlpha;                               // 0x60
        float m_LightBrightness;                        // 0x64
        float m_RecipFadeTime;                          // 0x68
        float m_RecipLightFadeTime;                     // 0x6C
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
        // CD2 0x8245C7F0, the deletion of an instance: unlinks the orphan, frees the nodes and the memory. The name is
        // ours; Release calls it where RuffKing's deletes the instance (docs/matching-notes.md).
        void Destroy();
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
    protected:
        // RuffKing's name. CD2 expands it in cParticleEffectManager::TerminateParticleEffect (0x827EB918).
        void Terminate() { m_StatusFlags = m_StatusFlags & 0xFFFFBFF0 | 4; }
        friend class cParticleEffectManager;
    public:
        // RuffKing's constructor; CD2 0x827DE738.
        cParticleEffectInstance(const cParticleEffectResource *resource, const cParticleEffectDataStream *stream, float priority,
            ParticleEffectParentPtr *parent);
        // RuffKing's names. SetMatrix is inline there (its out-of-line copy 0x823AB668); CD2 calls 0x824610F8 with the
        // instance and the matrix's address.
        const Fun_Runtime::Mtx &GetMatrix() const { return reinterpret_cast<const Fun_Runtime::Mtx &>(m_Matrix); }
        void SetMatrix(const Fun_Runtime::Mtx *mtx)
        {
            const float fOne = 1.0f;
            XMMATRIX matrix;
            matrix.r[0] = __vrlimi(mtx->GetRight(), __vspltisw(0), 1, 0);
            matrix.r[1] = __vrlimi(mtx->GetUp(), __vspltisw(0), 1, 0);
            matrix.r[2] = __vrlimi(mtx->GetAt(), __vspltisw(0), 1, 0);
            matrix.r[3] = __vrlimi(mtx->GetPos(), __vspltw(__lvlx(&fOne, 0), 0), 1, 0);
            m_Matrix = matrix;
        }
        // RuffKing's names, all inline there. CD2 has one copy of FadeOut (0x8245D410); FadeIn is expanded in
        // SpawnParticleEffect (0x827EB5F8), SetAllAlpha in the owners' SetAttachedVFXAlpha overrides (0x8261C148).
        // CD2 subtracts, compares the difference with zero and selects with fsel through a table of 1.0f and -1.0f: what
        // the LTCG link makes of a float ternary on `difference >= 0.0f` (docs/matching-notes.md, "Float selection").
        void FadeOut(float fTime, bool fade_lights)
        {
            if (IsTerminated())
                return;
            m_StatusFlags = (m_StatusFlags & ~0x2000) | 0x800;
            m_RecipFadeTime = 0.001f / RetFadeTime(fTime);
            if (fade_lights)
            {
                m_RecipLightFadeTime = m_RecipFadeTime;
                m_StatusFlags |= 0x4000;
            }
        }
        void FadeIn(float fTime)
        {
            if (m_StatusFlags & 0x800)
                return;
            m_Alpha = 0.0f;
            m_StatusFlags |= 0x2000;
            m_RecipFadeTime = 0.001f / RetFadeTime(fTime);
        }
        void SetAllAlpha(float alpha, bool set_lights)
        {
            m_Alpha = alpha - m_MaxAlpha >= 0.0f ? m_MaxAlpha : alpha;
            if (set_lights)
                m_LightBrightness = m_Alpha;
        }
        void AddRef() { ++m_RefCount; }
        bool IsTerminated() const { return (m_StatusFlags & 4) != 0; }
        void Release()
        {
            if (--m_RefCount == 0)
                Destroy();
        }
        void StopEmitters()
        {
            m_SpawnRateMod = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
            m_StatusFlags |= 0x10;
        }
        unsigned int GetStatusFlags() const { return m_StatusFlags; }
        // RuffKing's name. AllocNodes sets the flag when the manager has too few free node blocks and clears it once the
        // instance has its blocks (RuffKing 0x8293F400).
        bool NeedNodeAlloc() const { return (m_StatusFlags & 0x200) != 0; }
        float GetPriority() const { return m_Priority; }
        const cParticleEffectResource *GetResource() const { return m_pResource; }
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
        // The name is ours: the shortest fade, so that the reciprocal stays finite.
        static float RetFadeTime(float fTime) { return 0.00001f - fTime >= 0.0f ? 0.00001f : fTime; }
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
            CD2_OFFSET(cParticleEffectInstance, m_Priority, 0x50)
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

    inline cParticleEffectInstance *cParticleEffectResource::CreateInstance(const Fun_Runtime::Mtx *mtx, float priority,
        ParticleEffectParentPtr *parent)
    {
        if (!m_pData)
            return 0;
        float fPriority = priority < FLT_MAX ? priority : m_fDefaultPriority;
        cParticleEffectDataStream stream(m_pData->CPUData);
        cParticleEffectInstance *pInstance = new cParticleEffectInstance(this, &stream, fPriority, parent);
        if (mtx)
            pInstance->SetMatrix(mtx);
        return pInstance;
    }
}

#endif // VFX_CPARTICLEEFFECTINSTANCE_H
