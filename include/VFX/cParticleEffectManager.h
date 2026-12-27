#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cParticleEffectManager (Crackdown 2): STAND-IN. Bases cNonGameBase and GDb::cDebugPageHandler (0x7C), as in
// RuffKing's header; RetClassName (0x827DEDF8) is slot 11 of the vtable at 0x820098B8, as cNonGameBase's RetClassName. The member
// names and their order are RuffKing's; CD2's offsets are 0x50 lower and come from SpawnParticleEffect (0x827EB5F8),
// RetEffectId (0x827EB880), TerminateParticleEffect (0x827EB918) and the destructor (0x827EA450).
#ifndef VFX_CPARTICLEEFFECTMANAGER_H
#define VFX_CPARTICLEEFFECTMANAGER_H

#include "gom/non_game_base.h"
#include "Cmd/cConsoleCommand.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/vector.h"
#include "fun_runtime/map.h"
#include "fun_runtime/string.h"
#include "fun_runtime/vec3.h"

struct D3DSurface;
struct D3DTexture;
struct D3DVertexDeclaration;

namespace VFX
{
    class cShader;
    class cParticleEffectInstance;
    class cParticleEffectResource;
    struct ParticleEffectParentPtr;

    class cParticleEffectManager : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcParticleEffectManagerClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x827DED40 / 0x827DED50: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // The slots of CD2's tables that do not hold cNonGameBase's function: HandleEvents in the event handler's,
        // HandleAttributes and HandleDataInNewDesignBuild (the true-return stub) in the attribute handler's.
        virtual void HandleEvents(RWS::CMsg &msg);          // CD2 0x827EA9F0
        virtual void HandleAttributes(const RWS::CAttributePacket &packet); // 1: 0x822A3248
        virtual bool HandleDataInNewDesignBuild();          // 9: 0x8288FB78
        int RetEffectId(const char *); // RuffKing name; CD2 0x827EB880
        // RuffKing name. CD2 0x827EB918 marks the instance terminated and updates the manager's counters; the owners'
        // release sequences call it between SetAsOrphan and Release. CD2's body returns its `this` in r3, and the
        // chopper's effect loops keep the manager there across the call, so the return is modelled as this pointer.
        cParticleEffectManager *TerminateParticleEffect(cParticleEffectInstance *instance);
        // RuffKing's name and parameters. CD2 0x827EB5F8 is static: the effect ID comes first, and it reads the manager
        // from the global itself. The default arguments are ours: every CD2 caller passes true.
        static bool SpawnParticleEffect(int nEffectId, const Fun_Runtime::Mtx *pWorldMatrix, ParticleEffectParentPtr *pParent,
            cParticleEffectInstance **ppInstance, float fPriority, bool bUsePriority = true, float fFadeInTime = 0.0f);
        // RuffKing's names. CD2 0x827EA6E0 and 0x827EA810 are static: they read the manager from the global themselves.
        static int RegisterParticleEffectResource(const char *name, cParticleEffectResource *resource);
        static void UnregisterParticleEffectResource(const char *);
        // RuffKing's name; CD2 expands it in SpawnParticleEffect's budget test.
        unsigned int GetNumActiveInstances() const
        {
            return (m_pNextFreeEffectInstance - m_aEffectInstances) + (m_pNextNewEffectInstance - m_aNewEffectInstances)
                - m_nTerminatedInstances;
        }
        // Out of line: CD2 0x82358538 (MakeNew calls it).
        cParticleEffectManager();
        virtual ~cParticleEffectManager();
        // RuffKing's name; CD2 expands it in the destructor.
        static void FlushTextures();

    private:
        typedef Fun_Runtime::cMap<Fun_Runtime::cString, D3DTexture *> cTextureMap;
        // RuffKing's structures.
        struct InstanceRender
        {
            float Distance;                         // 0x0
            cParticleEffectInstance *Instance;      // 0x4
        };
        struct ParticleBufferFence
        {
            void *Ptr;                              // 0x0
            unsigned long Fence;                    // 0x4
            ParticleBufferFence *Next;              // 0x8
        };
        typedef Fun_Runtime::cMap<Fun_Runtime::cString, int> cEffectResourceMap;
        // RuffKing's name; CD2 0x822BA670.
        bool TerminateLowestPriorityInstance(float fBelowPriority);
        void FreeParticleBuffer();                          // RuffKing's name; CD2 0x827EA8E8
        // RuffKing's name; CD2 expands it in the destructor.
        void TermDownsampleBuffers();

        // RuffKing's name; CD2 0x822B9328, called by the constructor.
        static void InitShaders();
        static void InitSkinOverlayShaders();

        // The shader tables are RuffKing's, with its sizes; CD2 stores into them from 0x8377D530 to 0x8377DA8F. The names
        // of the index bits are ours, after the defines of the shader CD2 stores at each index.
        enum eParticleShader
        {
            BLEND_FRAMES = 0x01,
            LIGHTING = 0x02,
            NORMAL_MAP = 0x04,
            DISTORT = 0x08,                         // without NORMAL_MAP
            DONT_BLEND_NORMAL_MAP_FRAMES = 0x08,    // with it
            POINT_LIGHTS_1 = 0x10,
            POINT_LIGHTS_2 = 0x20,
            POINT_LIGHTS_N = 0x30,
            SOFT_CLIP = 0x40,
            NON_SCREEN_ALIGNED = 0x80
        };
        enum eMeshShader
        {
            MESH_LIGHTING = 0x1,
            MESH_PARTICLES = 0x2,
            MESH_BLEND_FRAMES = 0x4,
            MESH_DISTORT = 0x8
        };
        enum eTrailShader
        {
            PARTICLE_TRAIL = 0,
            TRAIL = 1,
            MULTI_TRAIL = 2,
            TRAIL_DISTORT = 0x4
        };
        // The two bits below these are the number of bones less one.
        enum eSkinOverlayShader
        {
            SKIN_BLEND_FRAMES = 0x04,
            SKIN_DISTORT = 0x08,
            SKIN_DISTORT_NORMAL_MAP = 0x10
        };
        static cShader *ms_pAnyBonesSkinOverlayShader[32];  // CD2 0x8377D530; ours: the shaders for any number of bones
        static cShader *ms_pSkinOverlayShader[32];          // CD2 0x8377D5B0
        static cShader *ms_pTrailShader[8];                 // CD2 0x8377D630
        static cShader *ms_pMeshShader[16];                 // CD2 0x8377D650
        static cShader *ms_pParticleShader[256];            // CD2 0x8377D690
        static cShader *ms_pLightningShader;                // CD2 0x838012F8
        static cShader *ms_pBlitDepthShader;                // CD2 0x838012FC
        static cShader *ms_pTorusDistortShader;             // CD2 0x83801300
        static cShader *ms_pBlitParticlesShader;            // CD2 0x83801304
        // Ours, after RuffKing's element arrays (sc_ParticleVertexElements and so on).
        static D3DVertexDeclaration *ms_pParticleVertexDecl;        // CD2 0x83801308
        static D3DVertexDeclaration *ms_pMeshVertexDecl;            // CD2 0x8380130C
        static D3DVertexDeclaration *ms_pMeshParticleVertexDecl;    // CD2 0x83801310
        static D3DVertexDeclaration *ms_pParticleTrailVertexDecl;   // CD2 0x83801314
        static D3DVertexDeclaration *ms_pTrailVertexDecl;           // CD2 0x83801318
        static D3DVertexDeclaration *ms_pLightningVertexDecl;       // CD2 0x8380131C
        static cTextureMap ms_TextureMap;                           // CD2 0x8390F3CC

        unsigned int m_nMaxInstances;                           // 0x80
        unsigned int m_nMaxParticles;                           // 0x84
        unsigned int m_nTerminatedInstances;                    // 0x88
        unsigned int m_nAllocatedParticles;                     // 0x8C
        unsigned char m_unmodelled90[0xC0 - 0x90];
        ParticleBufferFence *m_pFreeFences;                     // 0xC0
        unsigned char m_unmodelledC4[0xDC - 0xC4];
        cParticleEffectInstance **m_aEffectInstances;           // 0xDC
        cParticleEffectInstance **m_pNextFreeEffectInstance;    // 0xE0
        cParticleEffectInstance **m_pEffectInstancesEnd;        // 0xE4
        cParticleEffectInstance **m_aNewEffectInstances;        // 0xE8
        cParticleEffectInstance **m_pNextNewEffectInstance;     // 0xEC
        InstanceRender *m_aInstancePreRenderOrder;              // 0xF0
        InstanceRender *m_aInstanceRenderOrder;                 // 0xF4
        InstanceRender *m_aInstancePostRenderOrder;             // 0xF8
        Fun_Runtime::cVector<cParticleEffectResource *> m_vEffectResources; // 0xFC
        cEffectResourceMap m_EffectResourceMap;                 // 0x10C
        Fun_Runtime::Vec3 m_LightDir;                           // 0x120
        Fun_Runtime::Vec3 m_LightColour;                        // 0x130
        Fun_Runtime::Vec3 m_AmbientLight;                       // 0x140
        D3DTexture *m_pScreenTexture;                           // 0x150
        unsigned char m_unmodelled154[0x25C - 0x154];
        D3DSurface *m_pDownsampleBufferRT[5];                   // 0x25C
        D3DSurface *m_pDownsampleBufferDS[5];                   // 0x270
        unsigned char m_unmodelled284[0x298 - 0x284];
        unsigned int m_NumFreeNodeBlocks;                       // 0x298
        unsigned int m_NumReservedNodeBlocks;                   // 0x29C
        unsigned int m_NumTerminatedNodeBlocks;                 // 0x2A0
        unsigned char m_unmodelled2A4[0x2C8 - 0x2A4];
        bool m_EffectSpawnEnabled;                              // 0x2C8
        Cmd::cConsoleCommand m_TestParticlesCmd;                // 0x2CC
        Cmd::cConsoleCommand m_LoadParticleEffectCmd;           // 0x2EC
        Cmd::cConsoleCommand m_UnloadParticleEffectCmd;         // 0x30C
        Cmd::cConsoleCommand m_EnableParticlesCmd;              // 0x32C
        Cmd::cConsoleCommand m_AttachParticlesCmd;              // 0x34C

        CD2_LAYOUT_CHECKS(cParticleEffectManager,
            CD2_SIZE(cParticleEffectManager, 0x370)
            CD2_OFFSET(cParticleEffectManager, m_nMaxInstances, 0x80)
            CD2_OFFSET(cParticleEffectManager, m_pFreeFences, 0xC0)
            CD2_OFFSET(cParticleEffectManager, m_aEffectInstances, 0xDC)
            CD2_OFFSET(cParticleEffectManager, m_vEffectResources, 0xFC)
            CD2_OFFSET(cParticleEffectManager, m_EffectResourceMap, 0x10C)
            CD2_OFFSET(cParticleEffectManager, m_pScreenTexture, 0x150)
            CD2_OFFSET(cParticleEffectManager, m_pDownsampleBufferRT, 0x25C)
            CD2_OFFSET(cParticleEffectManager, m_NumFreeNodeBlocks, 0x298)
            CD2_OFFSET(cParticleEffectManager, m_EffectSpawnEnabled, 0x2C8)
            CD2_OFFSET(cParticleEffectManager, m_TestParticlesCmd, 0x2CC))

    };
    extern cParticleEffectManager *g_pParticleEffectManager;
}

#endif // VFX_CPARTICLEEFFECTMANAGER_H
