#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cProjectedDecal (Crackdown 2): STAND-IN. Bases cNonGameBase and GDb::cDebugPageHandler, as in RuffKing's header;
// RetClassName (0x827A5688) is slot 11 of the vtable at 0x820099E0, as cNonGameBase's RetClassName. Members from
// RuffKing's header in its order, at the offsets CD2's constructor (0x827A6678), destructor (0x827A6A98), InitShaders
// (0x827A6C08) and InitBuffers (0x827A6F38) use; CD2's class is 0x28C bytes.
#ifndef VFX_CPROJECTEDDECAL_H
#define VFX_CPROJECTEDDECAL_H

#include <xtl.h>
#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "Cmd/cConsoleCommand.h"
#include "fun_runtime/map.h"
#include "fun_runtime/string.h"
#include "fun_runtime/vector.h"

namespace Fun_Runtime
{
    class Mtx;
}

namespace PHYSICS
{
    class cDynamicBody;
}

namespace VFX
{
    class cShader;
    // RuffKing's decal vertex (VFX/SphericalDecalVertex.h).
    struct SphericalDecalVertex;
    class cProjectedDecal;

    // RuffKing's singleton pointer (CD2 0x83801184): the constructor sets it, the destructor clears it.
    extern cProjectedDecal *g_pProjectedDecal;

    // CD2 0x827A6678 installs the derived cDebugPageHandler table 0x82000CB0 at +0x7C, so this base is
    // GDb::cDebugPageHandler (the same 4-byte secondary base cZoneManager has there).
    class cProjectedDecal : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcProjectedDecalClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x827A55D0 / 0x827A55E0: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x827A7280: virtual slot 1 of the table at 0x820099E0. Names from RuffKing's header.
        virtual void HandleAttributes(const RWS::CAttributePacket &attributes);
        // CD2 0x827A6C08: creates the decal shaders and vertex declarations; the constructor calls it.
        void InitShaders();
        // CD2 0x827A6F38: rebuilds the decal buffers; HandleAttributes calls it after CMD_MaxDecals.
        void InitBuffers();
        // CD2 0x822E21E0 (order-list region); RuffKing's signature.
        void UpdateAttachedDecals(const unsigned int start, const unsigned int end);
        // CD2 0x827A7498: HandleEvents calls it with the frame's delta time.
        void Update(float fDeltaTime);
        // RuffKing's attribute command ids (CD2's switch uses 0..4).
        enum LoadParameterTypes
        {
            CMD_MaxDecals = 0,
            CMD_DecalFadeNear = 1,
            CMD_DecalFadeFar = 2,
            CMD_DecalFadeTime = 3,
            CMD_FalloffPower = 4,
            SIZE_ATTRIBUTE = 5,
            LAST_ATTRIBUTE = 0x7FFFFFFF,
        };
    public:
        // Out of line: CD2 0x827A6678 (MakeNew calls it).
        cProjectedDecal();
        // CD2 0x827A6A98 (its deleting destructor 0x827A6A48 calls it). RuffKing's TermShaders and TermBuffers have
        // no copies in CD2: the destructor holds their code.
        virtual ~cProjectedDecal();
        // Primary slot 9: CD2's shared true-returning body 0x8288FB78 (RuffKing declares the inline override).
        virtual bool HandleDataInNewDesignBuild() { return true; }
        // CD2 0x827A7458: CEventHandler slot 5 of the table at 0x8214DCC8.
        virtual void HandleEvents(RWS::CMsg &message);

        // Console-command callbacks the constructor (0x827A6678) registers; names from RuffKing's header.
        static void TestDecal(void *pObjectUntyped, wchar_t *sArgs);        // CD2 0x827A8EC0
        static void TestPlanarDecal(void *pObjectUntyped, wchar_t *sArgs);  // CD2 0x827A90B0
        static void TestHemiDecal(void *pObjectUntyped, wchar_t *sArgs);    // CD2 0x827A9228
        // CD2 0x821E8528 (order-list region), registered as "rebuilddecal"; RuffKing has no such callback, the name
        // is ours, after the command.
        static void RebuildDecal(void *pObjectUntyped, wchar_t *sArgs);
        static void SetDecalFalloff(void *pObjectUntyped, wchar_t *sArgs);
        static void SetDecalRange(void *pObjectUntyped, wchar_t *sArgs);
        static void SetDecalFade(void *pObjectUntyped, wchar_t *sArgs);
        static void Pause(void *pObjectUntyped, wchar_t *sArgs);
        // CD2 0x827A9518 (RuffKing's name): the number a texture is registered under; it loads the texture the first time.
        static unsigned int GetTextureID(const char *name);

    private:
        // CD2 0x827A6678 initializes 0x80..0x98; RuffKing's names, shifted by the larger cNonGameBase.
        unsigned int m_MaxDecals;        // 0x80
        unsigned int m_DecalBufferSize;  // 0x84
        float m_FadeNear;                // 0x88
        float m_FadeFar;                 // 0x8C
        float m_FadeTime;                // 0x90
        float m_Time;                    // 0x94
        float m_FalloffPower;            // 0x98
        // InitShaders (0x827A6C08) creates the shaders at 0x9C..0xBC and the two vertex declarations; the destructor
        // deletes and releases them. The declarations are not in RuffKing's class (which keeps them static); their
        // names are ours, after RuffKing's sc_SphericalDecalVertexElements and sc_ClippedSphericalDecalVertexElements.
        cShader *m_pSphericalDecalShader[8];                    // 0x9C
        cShader *m_pClippedPlanarDecalShader;                   // 0xBC
        D3DVertexDeclaration *m_pSphericalDecalVertexDecl;      // 0xC0
        D3DVertexDeclaration *m_pClippedSphericalDecalVertexDecl; // 0xC4
        // InitBuffers (0x827A6F38) sets up the three vertex-buffer headers over one block whose start is
        // m_pSphericalDecalVertices[0], and allocates the three per-decal arrays.
        D3DVertexBuffer m_SphericalDecalVertexBuffer[3];        // 0xC8
        SphericalDecalVertex *m_pSphericalDecalVertices[3];     // 0x128
        unsigned int *m_pDecalType;                             // 0x134
        PHYSICS::cDynamicBody **m_pDecalBody;                   // 0x138
        Fun_Runtime::Mtx *m_pDecalMatrix;                       // 0x13C
        unsigned int m_SphericalDecalHead;                      // 0x140
        unsigned int m_SphericalDecalTail;                      // 0x144
        unsigned int m_NumSphericalDecals;                      // 0x148
        unsigned int m_RenderPtr;                               // 0x14C
        unsigned int m_RenderNum;                               // 0x150
        unsigned int m_NumClippedDecals;                        // 0x154
        unsigned int m_DecalBuffer;                             // 0x158
        unsigned int m_DecalRenderBuffer;                       // 0x15C
        unsigned int m_NextDecalID;                             // 0x160
        unsigned int m_DecalHeadID;                             // 0x164
        bool m_Paused;                   // 0x168 (constructor zeroes it; Update 0x827A7498 tests it)
        bool m_DidUpdate;                                       // 0x169
        // The constructor registers the first eight in this order (RuffKing's member order and callbacks).
        Cmd::cConsoleCommand m_TestDecalCmd;                    // 0x16C
        Cmd::cConsoleCommand m_TestPlanarDecalCmd;              // 0x18C
        Cmd::cConsoleCommand m_TestHemiDecalCmd;                // 0x1AC
        Cmd::cConsoleCommand m_RebuildDecalCmd;                 // 0x1CC
        Cmd::cConsoleCommand m_DecalFalloffCmd;                 // 0x1EC
        Cmd::cConsoleCommand m_DecalRangeCmd;                   // 0x20C
        Cmd::cConsoleCommand m_DecalFadeCmd;                    // 0x22C
        Cmd::cConsoleCommand m_PauseCmd;                        // 0x24C
        Cmd::cConsoleCommand m_EnableClipCmd;                   // 0x26C

        typedef Fun_Runtime::cMap<Fun_Runtime::cString, unsigned int> cTextureMap;
        static cTextureMap ms_TextureMap;                       // CD2 0x838F63E4
        static Fun_Runtime::cVector<D3DTexture *> ms_Textures;  // CD2 0x838F63F0

        CD2_LAYOUT_CHECKS(cProjectedDecal,
            CD2_SIZE(cProjectedDecal, 0x28C)
            CD2_OFFSET(cProjectedDecal, m_MaxDecals, 0x80)
            CD2_OFFSET(cProjectedDecal, m_DecalBufferSize, 0x84)
            CD2_OFFSET(cProjectedDecal, m_FadeNear, 0x88)
            CD2_OFFSET(cProjectedDecal, m_FadeFar, 0x8C)
            CD2_OFFSET(cProjectedDecal, m_FadeTime, 0x90)
            CD2_OFFSET(cProjectedDecal, m_Time, 0x94)
            CD2_OFFSET(cProjectedDecal, m_FalloffPower, 0x98)
            CD2_OFFSET(cProjectedDecal, m_pSphericalDecalShader, 0x9C)
            CD2_OFFSET(cProjectedDecal, m_pClippedPlanarDecalShader, 0xBC)
            CD2_OFFSET(cProjectedDecal, m_pSphericalDecalVertexDecl, 0xC0)
            CD2_OFFSET(cProjectedDecal, m_pClippedSphericalDecalVertexDecl, 0xC4)
            CD2_OFFSET(cProjectedDecal, m_SphericalDecalVertexBuffer, 0xC8)
            CD2_OFFSET(cProjectedDecal, m_pSphericalDecalVertices, 0x128)
            CD2_OFFSET(cProjectedDecal, m_pDecalType, 0x134)
            CD2_OFFSET(cProjectedDecal, m_pDecalBody, 0x138)
            CD2_OFFSET(cProjectedDecal, m_pDecalMatrix, 0x13C)
            CD2_OFFSET(cProjectedDecal, m_SphericalDecalHead, 0x140)
            CD2_OFFSET(cProjectedDecal, m_NumSphericalDecals, 0x148)
            CD2_OFFSET(cProjectedDecal, m_DecalBuffer, 0x158)
            CD2_OFFSET(cProjectedDecal, m_NextDecalID, 0x160)
            CD2_OFFSET(cProjectedDecal, m_DecalHeadID, 0x164)
            CD2_OFFSET(cProjectedDecal, m_Paused, 0x168)
            CD2_OFFSET(cProjectedDecal, m_DidUpdate, 0x169)
            CD2_OFFSET(cProjectedDecal, m_TestDecalCmd, 0x16C)
            CD2_OFFSET(cProjectedDecal, m_PauseCmd, 0x24C)
            CD2_OFFSET(cProjectedDecal, m_EnableClipCmd, 0x26C))

    };

    // CD2 0x827A5698: the largest vertical extent among the current decal type's tiling rects.
    unsigned int GetMaxDecalTileExtent();
}

#endif // VFX_CPROJECTEDDECAL_H
