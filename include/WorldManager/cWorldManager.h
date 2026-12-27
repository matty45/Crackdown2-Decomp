#ifndef WorldManager_cWorldManager_H
#define WorldManager_cWorldManager_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "fun_runtime/class.h"
#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "WorldManager/cEnvironmentWorldMap.h"
#include "fun_runtime/vectorip.h"
#include <algorithm>

namespace RWS { class CResource; }

namespace WorldManager
{
    class cLOD4Environment;
    class cStaticEnvironment;

    // CD2 constructor 0x82278B80 calls cNonGameBase and constructs the debug
    // interface at +0x7C; the release build differs from Burn's base hierarchy.
    class cWorldManager : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        // Returns g_pWorldManager; getter name is ours. Registered as the static script function "RetWorldManager".
        static cWorldManager *RetInstance();
        // CD2 0x82809B40, registered as the script method "IsCollisionLoadedAt" (RegisterMethods 0x82809CD8): walks the
        // world map's blocks around the position with TestForCollision_Callback. Body not written yet.
        bool IsCollisionLoadedAt(Fun_Runtime::OldVec3 vPosition);
        // RuffKing's (out of line there, 0x82994CC8: std::find, then erase); CD2 expands it in cLOD4Environment's
        // destructor (0x82807A38) beside a call to ~cVectorip, where an ordinary inline is left a call by the LTCG
        // inliner: __forceinline.
        __forceinline void UnregisterLOD4Block(cLOD4Environment *pLOD4Block)
        {
            cLOD4Environment **it = std::find(m_vpLOD4Blocks.begin(), m_vpLOD4Blocks.end(), pLOD4Block);
            if (it != m_vpLOD4Blocks.end())
                m_vpLOD4Blocks.erase(it);
        }
    public:
        // CD2 0x82809B30: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcWorldManagerClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x82809A68 / 0x82809A78: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
    public:
        // Out of line: CD2 0x82278B80 (MakeNew calls it).
        cWorldManager();
        virtual ~cWorldManager(); // CD2 0x82809E00
        // RuffKing's overrides; CD2's tables hold this class's code for them (primary 0x82009368 slot 1: 0x82809ED8;
        // CEventHandler table 0x821558A8 slot 5: 0x8220A960).
        virtual void HandleAttributes(const RWS::CAttributePacket &attr);
        virtual void HandleEvents(RWS::CMsg &pMsg);

    private:
        // RuffKing/Burn's teleport resource record: {block, resource, mandatory}, 12 bytes.
        struct tTeleportResource
        {
            cStaticEnvironment *pEnvBlock; // 0x0
            RWS::CResource *pResource;     // 0x4
            bool bMandatory;               // 0x8
        };
        typedef Fun_Runtime::cVectorip<tTeleportResource, 100> cTPResList;

        // CD2 0x8280A4A0 iterates m_TeleportResourceLists at +0x11A0 (RuffKing's +0x1200 less the 0x60-byte base shift).
        static void AddEnvBlockToTeleportList_Callback(cStaticEnvironment *pEnvBlock, void *pData);
        // CD2 0x82809B40 (IsCollisionLoadedAt) passes this to the world-map range walk.
        static void TestForCollision_Callback(cStaticEnvironment *pEnvBlock, void *pData);

        unsigned char m_unmodelled80[0x860 - 0x80];
        // RuffKing's members (+0x8C0 and +0x9D0 there): cLOD4Environment's destructor searches the blocks from +0x870
        // to the end pointer at +0x860; CD2's destructor destroys the map at +0x970.
        Fun_Runtime::cVectorip<cLOD4Environment *, 64> m_vpLOD4Blocks;
        cEnvironmentWorldMap m_WorldMap;
        // CD2 0x8280A5D8 (IsWaitingOnGraphics) walks this list from +0x9A0; it fills the gap before +0x1180 exactly.
        Fun_Runtime::cVectorip<cStaticEnvironment *, 500> m_vpLOD1Blocks;
        // RuffKing's members at -0x60 (the base shift): CD2 HandleAttributes 0x82809ED8 stores 0x118C..0x1194.
        unsigned int m_nMaxLOD1Blocks;      // 0x1180
        unsigned int m_nMaxLOD3Blocks;      // 0x1184
        unsigned int m_nMaxPhysBlocks;      // 0x1188
        unsigned int m_nFadeInTime_ms;      // 0x118C
        unsigned int m_nFadeOutTime_ms;     // 0x1190
        float m_fOffScreenPriorityPenalty;  // 0x1194
        unsigned int m_nLoadedLOD3Groups;   // 0x1198
        bool m_bImmediateLoad;              // 0x119C
        bool m_bBossDead;                   // 0x119D
        bool m_bPhysicsLocked;              // 0x119E
        unsigned char m_unmodelled119F[0x11A0 - 0x119F];
        // CD2 0x8280A4A0 selects one of these with a 0x4C0-byte stride; they end the class at 0x5DA0.
        Fun_Runtime::cVectorip<tTeleportResource, 100> m_TeleportResourceLists[16]; // 0x11A0

        CD2_LAYOUT_CHECKS(cWorldManager, CD2_SIZE(cWorldManager, 0x5DA0)
            CD2_OFFSET(cWorldManager, m_vpLOD4Blocks, 0x860)
            CD2_OFFSET(cWorldManager, m_WorldMap, 0x970)
            CD2_OFFSET(cWorldManager, m_vpLOD1Blocks, 0x9A0)
            CD2_OFFSET(cWorldManager, m_nMaxLOD1Blocks, 0x1180)
            CD2_OFFSET(cWorldManager, m_nFadeInTime_ms, 0x118C)
            CD2_OFFSET(cWorldManager, m_fOffScreenPriorityPenalty, 0x1194)
            CD2_OFFSET(cWorldManager, m_TeleportResourceLists, 0x11A0))

    };

    // RuffKing's name (WorldManager::g_pWorldManager); CD2's constructor 0x82278B80 stores the manager at 0x83801548
    // and its destructor clears it.
    extern cWorldManager *g_pWorldManager;
}

#endif
