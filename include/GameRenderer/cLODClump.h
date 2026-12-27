// GameRenderer::cLODClump and GameRenderer::cClump (Crackdown 2): STAND-INS for the members CD2's inlined accessors
// reach. Names and order from RuffKing's GameRenderer/cLODClump.h and cClump.h; offsets are CD2's:
// - cLODClump keeps one cClump per buffer, indexed by GameRenderer::g_nGameIndex (CD2 0x83800D28; RuffKing defines it
//   in cTestRenderer.cpp). CD2's code reaches the current one at +0x80 + 0x320 * g_nGameIndex (cVehicle's Show,
//   0x826CFE90; cPhantomBody 0x8268AA80 copies the body matrix to +0x80), so CD2's cClump is 0x320 bytes (RuffKing's
//   is 0x280) and the clumps start at 0x80 (RuffKing: 0x60).
// - cClump: m_BaseMatrix at 0 (the matrix 0x8268AA80 stores); m_nRootNode and m_nNumFrames at 0x48/0x49 and m_bVisible
//   at 0x58, 4 bytes above RuffKing's (cVehicle slot 398, 0x826D48D0, bounds a frame index by them; Show stores the
//   flag); m_Frames at 0x118: its 130 entries end the class at 0x320.
// - SetVisibility and GetGameVisibility: RuffKing's SetVisibility (0x8276EE08) stores the flag of the current clump and
//   sets dirty bit 2; CD2 expands both inline in every caller (Show; cStaticEnvironment 0x82809550; cEquipment's
//   GetVisibility 0x82605A18, which RuffKing's 0x826C3570 also reads directly).
#ifndef GAMERENDERER_CLODCLUMP_H
#define GAMERENDERER_CLODCLUMP_H

#include "cd2/layout.h"
#include "fun_runtime/mtx.h"
#include "GameRenderer/cClumpInfo.h"
#include "GameRenderer/cFrame.h"

class cGameBase;

namespace GameRenderer
{
    class cClump;

    // STAND-IN: RuffKing's node of a clump, 12 bytes smaller here: CD2's cGameBase::FindPartialNamedFrame (0x823C04A0)
    // reads the clump at 0x54 and the node index at 0x5E.
    class cFrameData
    {
    public:
        const Fun_Runtime::Mtx &RetGameTransform() const { return m_Transform; }
        inline const cNodeInfo *RetPtrNodeInfo() const;

    protected:
        Fun_Runtime::Mtx m_Transform;                       // 0x0
        unsigned char m_unknown40[0x54 - 0x40];
        cClump *m_pClump;                                   // 0x54
        unsigned char m_unknown58[0x5E - 0x58];
        unsigned char m_nNodeIndex;                         // 0x5E

        CD2_LAYOUT_CHECKS(cFrameData,
            CD2_SIZE(cFrameData, 0x60)
            CD2_OFFSET(cFrameData, m_pClump, 0x54)
            CD2_OFFSET(cFrameData, m_nNodeIndex, 0x5E))
    };

    // RuffKing's name and type (cTestRenderer.cpp): the buffer the game side writes.
    extern unsigned int g_nGameIndex;

    class cClump
    {
    public:
        void SetBaseMtx(const Fun_Runtime::Mtx &mtx)
        {
            m_BaseMatrix = mtx;
        }

        Fun_Runtime::Mtx m_BaseMatrix;                      // 0x0
    private:
        unsigned char m_unknown40[0x48 - 0x40];
    public:
        unsigned char m_nRootNode;                          // 0x48
        unsigned char m_nNumFrames;                         // 0x49
    private:
        unsigned char m_unknown4A[0x58 - 0x4A];
    public:
        bool m_bVisible;                                    // 0x58
        char m_nForceLOD;                                   // 0x59: cLOD4Environment's LockLOD (0x82807FC8)
    private:
        unsigned char m_unknown5A[0x64 - 0x5A];
    public:
        cClumpInfo *m_pClumpInfo;                           // 0x64
    private:
        unsigned char m_unknown68[0x118 - 0x68];
    public:
        // RuffKing's name. FindPartialNamedFrame's signed test of the pointer is that of an accessor's result.
        cClumpInfo *RetPtrClumpInfo() { return m_pClumpInfo; }
        cFrameData *m_Frames[130];                          // 0x118

        // RuffKing's name; CD2 expands it into cFrame::RetGameTransform.
        cFrameData *RetPtrFrame(unsigned int nFrame)
        {
            if (nFrame >= m_nNumFrames)
                return 0;
            return m_Frames[nFrame];
        }

        CD2_LAYOUT_CHECKS(cClump,
            CD2_SIZE(cClump, 0x320)
            CD2_OFFSET(cClump, m_nRootNode, 0x48)
            CD2_OFFSET(cClump, m_bVisible, 0x58)
            CD2_OFFSET(cClump, m_nForceLOD, 0x59)
            CD2_OFFSET(cClump, m_pClumpInfo, 0x64)
            CD2_OFFSET(cClump, m_Frames, 0x118))
    };

    // RuffKing's (out of line there); CD2 expands it into FindPartialNamedFrame.
    inline const cNodeInfo *cFrameData::RetPtrNodeInfo() const
    {
        return &m_pClump->m_pClumpInfo->m_pNodes[m_nNodeIndex];
    }

    class cLODClump
    {
    public:
        // RuffKing's flags (cLODClump.h).
        enum eDirtyFlags
        {
            eDF_cLODClump_TermLOD = (1 << 0),
            eDF_cLODClump_SetVisibility = (1 << 1),
            eDF_cLODClump_SetAllFrameVisibility = (1 << 2),
            eDF_cLODClump_SetDMorphProportion = (1 << 3),
            eDF_cLODClump_SetDMorphProportion2 = (1 << 4),
            eDF_cLODClump_InitLOD = (1 << 5),
            eDF_cLODClump_RefreshGraphics = (1 << 6),
            eDF_cLODClump_RemoveGraphics = (1 << 7),
            eDF_cLODClump_SetPartsVisible = (1 << 8),
            eDF_cLODClump_SetMorphAnimTime = (1 << 9),
            eDF_cLODClump_AddMorphAnimTime = (1 << 10),
            eDF_cLODClump_SetAnim = (1 << 11),
            eDF_cLODClump_SetAnimEventSeq = (1 << 12),
            eDF_cLODClump_SetAnimTime = (1 << 13),
            eDF_cLODClump_AddAnimTime = (1 << 14),
            eDF_cLODClump_SetLooping = (1 << 15),
            eDF_cLODClump_SetTransform = (1 << 16),
            eDF_cLODClump_SetFadeOverride = (1 << 17),
            eDF_cFrame_SetIsVisible = (1 << 18),
            eDF_cFrame_SetGameTransform = (1 << 19),
            eDF_HUD_Update = (1 << 20),
            eDF_SetEmissive = (1 << 21),
            eDF_cLODClump_SetForceLOD = (1 << 22),
        };

        // RuffKing's; CD2's cVehicleDamageProp::Init (0x827320B8) stores LODTYPE_VEHICLE in its clump.
        enum LODType
        {
            LODTYPE_DEFAULT = 0,
            LODTYPE_ENVIRONMENT,
            LODTYPE_VEHICLE,
            LODTYPE_CHARACTER,
            LODTYPE_PROP,
            LODTYPE_MAX,
        };

        void SetDirty(eDirtyFlags eFlag)
        {
            m_nDirtyFlags |= eFlag;
        }

        void SetVisibility(bool bVisible)
        {
            if (bVisible != m_LODClumps[g_nGameIndex].m_bVisible)
            {
                m_LODClumps[g_nGameIndex].m_bVisible = bVisible;
                SetDirty(eDF_cLODClump_SetVisibility);
            }
        }

        void SetForceLOD(char nLOD)
        {
            m_LODClumps[g_nGameIndex].m_nForceLOD = nLOD;
            SetDirty(eDF_cLODClump_SetForceLOD);
        }

        void ClearForceLOD()
        {
            SetForceLOD(-1);
        }

        bool GetGameVisibility() const
        {
            return m_LODClumps[g_nGameIndex].m_bVisible;
        }

        unsigned int m_nID;                                 // 0x0
        cGameBase *m_pGameBase;                             // 0x4
        unsigned int m_nDirtyFlags;                         // 0x8
    private:
        unsigned char m_unknownC[0x10 - 0xC];
    public:
        LODType m_LODType;                                  // 0x10
    private:
        unsigned char m_unknown14[0x68 - 0x14];
    public:
        // RuffKing's name, 0x20 above its 0x48 like m_LODClumps below; CD2 cProp::NotifyDetonation (0x8272BE40)
        // stores 1.0 here when the prop detonates.
        float m_fBurntFraction;                             // 0x68
    private:
        unsigned char m_unknown6C[0x80 - 0x6C];
    public:
        cClump m_LODClumps[2];                              // 0x80

        CD2_LAYOUT_CHECKS(cLODClump,
            CD2_OFFSET(cLODClump, m_nDirtyFlags, 0x8)
            CD2_OFFSET(cLODClump, m_LODType, 0x10)
            CD2_OFFSET(cLODClump, m_fBurntFraction, 0x68)
            CD2_OFFSET(cLODClump, m_LODClumps, 0x80))
    };
}

inline GameRenderer::cClump &cFrame::RetGameClump() const
{
    return m_pLODClump->m_LODClumps[GameRenderer::g_nGameIndex];
}

// RuffKing's inlines (no copy there either). Force-inline, both: CD2 expands them in every caller (cProp's AttachVFX
// 0x822C33E8, InitAttachedLights 0x8272C058 and SpawnH2HVFX 0x8272C490), more calls than the compiler expands unasked.
__forceinline bool cFrame::IsValid() const
{
    if (!m_pLODClump)
        return false;
    const GameRenderer::cClump &clump = m_pLODClump->m_LODClumps[GameRenderer::g_nGameIndex];
    if (m_nIndex < clump.m_nRootNode)
        return false;
    return m_nIndex - clump.m_nRootNode < clump.m_nNumFrames;
}

inline const Fun_Runtime::Mtx &cFrame::RetGameTransform()
{
    return RetGameClump().RetPtrFrame(m_nIndex - RetGameClump().m_nRootNode)->RetGameTransform();
}

__forceinline Fun_Runtime::Mtx cFrame::RetWorldSpaceTransform()
{
    return RetGameTransform() * RetGameClump().m_BaseMatrix;
}

#endif // GAMERENDERER_CLODCLUMP_H
