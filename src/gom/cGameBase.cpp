// Script registrar source ownership: CD2 initializer 0x82FD68E8 names cGameBase,
// and cleanup 0x8303FD60 destroys the same descriptor. Shared interface names are ours.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/game_base.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "rws/classfactory.h"
#include "gom/proto_registrar.h"
#include "cd2/memory.h"
#include "GameRenderer/cLODClump.h"
#include <string.h>

    cFrame cGameBase::FindPartialNamedFrame(const char *sFrameName, GameRenderer::cLODClump *pClump)
    {
        GameRenderer::cLODClump *pLODClump = pClump ? pClump : m_pClump;
        if (!pLODClump || !pLODClump->m_LODClumps[GameRenderer::g_nGameIndex].RetPtrClumpInfo())
            return cFrame_Invalid;
        for (unsigned char i = pLODClump->m_LODClumps[GameRenderer::g_nGameIndex].m_nRootNode;
             i < pLODClump->m_LODClumps[GameRenderer::g_nGameIndex].m_nNumFrames
                 + pLODClump->m_LODClumps[GameRenderer::g_nGameIndex].m_nRootNode;
             ++i)
        {
            const char *sName = pLODClump->m_LODClumps[GameRenderer::g_nGameIndex]
                .RetPtrFrame(i - pLODClump->m_LODClumps[GameRenderer::g_nGameIndex].m_nRootNode)->RetPtrNodeInfo()->name;
            if (sName && strstr(sName, sFrameName))
                return cFrame(pLODClump, i);
        }
        return cFrame_Invalid;
    }

    static Fun_Runtime::cScriptTypeRegistrar<cGameBase> cGameBaseScriptRegistrar(
        "cGameBase", "cNonGameBase");

    Fun_Runtime::cClass &cGameBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x3EF, "cGameBase", 0x120);
        return *descriptor;
    }

    const Fun_Runtime::cClass *cGameBase::ms_pcGameBaseClass = &cGameBase::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cGameBasecNonGameBaseInheritRegistrar(
        cGameBase::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cGameBaseRegistrar(
        "cGameBase", cGameBase::MakeNew, 0x120, false);

    static GOM::cProtoRegistrar cGameBaseSpawningRegistrar(
        cGameBase::StaticCreateClass(), cGameBase::SpawnFromPrototype);
