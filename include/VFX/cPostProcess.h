// VFX::cPostProcess (Crackdown 2): the colour-grading post process. Name, members and their offsets from RuffKing
// (VFX/PostProcess.h); CD2 agrees: GetInstance (0x827DB630) allocates 0x20 bytes, stores this class's table 0x821518F0,
// clears the two shader pointers and the remap texture at 4..0xC, sets the active slot (+0x10) to 4 and the dirty and
// enabled flags (+0x14, +0x18) to 1, then calls Initialize (0x827DB7A8). The destructor (0x827DB708) expands Destroy:
// it releases the texture and deletes both shaders. cBeaconExplosionEffect saves and restores the active slot.
#ifndef VFX_CPOSTPROCESS_H
#define VFX_CPOSTPROCESS_H

#include <xtl.h>
#include "VFX/cShader.h"
#include "cd2/layout.h"

namespace VFX
{
    class cPostProcess
    {
    public:
        // CD2's GetInstance inlines this constructor (docs/matching-notes.md, Inlining).
        __forceinline cPostProcess()
        {
            m_pRemapTexture = 0;
            m_pShader = 0;
            m_pSimpleShader = 0;
            m_bDirty = 1;
            m_iActiveSlot = 4;
            m_bEnabled = 1;
        }
        virtual ~cPostProcess();
        static cPostProcess *GetInstance();
        // RuffKing's (out of line there, 0x8234A8F8 and 0x829383A0); CD2 expands them in cBeaconExplosionEffect's
        // Initialize (0x828052B8) and OnRemove (0x82805320). A valid slot is stored and marks the remap dirty.
        unsigned long GetActiveSlot() { return m_iActiveSlot; }
        void SetActiveSlot(unsigned long dwSlot)
        {
            if (dwSlot <= 4)
            {
                m_iActiveSlot = dwSlot;
                m_bDirty = 1;
            }
        }

    private:
        int Initialize();
        // RuffKing's (out of line there, 0x829387C0); CD2 expands it in the destructor, which an ordinary inline
        // function does not get.
        __forceinline void Destroy()
        {
            if (m_pRemapTexture)
            {
                m_pRemapTexture->Release();
                m_pRemapTexture = 0;
            }
            if (m_pShader)
            {
                delete m_pShader;
                m_pShader = 0;
            }
            if (m_pSimpleShader)
            {
                delete m_pSimpleShader;
                m_pSimpleShader = 0;
            }
        }

        cShader *m_pShader;                 // 0x4
        cShader *m_pSimpleShader;           // 0x8
        D3DTexture *m_pRemapTexture;        // 0xC
        int m_iActiveSlot;                  // 0x10
        int m_bDirty;                       // 0x14
        int m_bEnabled;                     // 0x18
        int m_bSimple;                      // 0x1C

        CD2_LAYOUT_CHECKS(cPostProcess,
            CD2_SIZE(cPostProcess, 0x20)
            CD2_OFFSET(cPostProcess, m_pRemapTexture, 0xC)
            CD2_OFFSET(cPostProcess, m_bSimple, 0x1C))
    };
}

#endif // VFX_CPOSTPROCESS_H
