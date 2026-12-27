// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "WorldManager/cWorldManager.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/static_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "GMan/cGameManager.h"
#include "rws/logic.h"
#include "WorldManager/cStaticEnvironment.h"
#include "rws/CResource.h"

namespace WorldManager
{
    cWorldManager *g_pWorldManager;

    const Fun_Runtime::cClass &cWorldManager::RetClass() const
    {
        return *ms_pcWorldManagerClass;
    }

    bool cWorldManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcWorldManagerClass->IsA(c);
    }

    const char *cWorldManager::RetClassName() const
    {
        return "cWorldManager";
    }

    Fun_Runtime::cClass &cWorldManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cWorldManagerClass = new Fun_Runtime::cClass(0x60D, "cWorldManager", 0x5DA0);
        return *cWorldManagerClass;
    }

    const Fun_Runtime::cClass *cWorldManager::ms_pcWorldManagerClass = &cWorldManager::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cWorldManagerRegistrar(
        "cWorldManager", cWorldManager::MakeNew, 0x5DA0, false);

    // CD2 0x8300CFA8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cWorldManagercNonGameBaseInheritRegistrar(
        WorldManager::cWorldManager::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x8300D010: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cWorldManagercDebugPageHandlerInheritRegistrar(
        WorldManager::cWorldManager::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());

    // CD2 0x82809AD8: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cWorldManager::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cWorldManager;
    }

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cWorldManager> cWorldManagerScriptRegistrar(
        "cWorldManager", "cNonGameBase");

    const Fun_Runtime::cScriptTypeRegistration *cWorldManager::RetScriptTypeRegistration() const
    {
        return &cWorldManagerScriptRegistrar;
    }
}

namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<WorldManager::cWorldManager>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("IsCollisionLoadedAt", &WorldManager::cWorldManager::IsCollisionLoadedAt));
        m_lStaticMethods.push_back(
            CreateStaticScriptMethod("RetWorldManager", m_pName, &WorldManager::cWorldManager::RetInstance));
    }
}

namespace WorldManager
{

    cWorldManager::~cWorldManager()
    {
        UnLinkMsg(RWS::iMsgRunningTick);
        UnLinkMsg(RWS::iMsgRunningPreTick);
        UnLinkMsg(iMsgBeginPlay);
        g_pWorldManager = NULL;
    }

    // CD2 0x82809ED8: cWorldManager's attribute handler; the fade times are stored in milliseconds.
    void cWorldManager::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        RWS::CAttributeHandler::HandleAttributes(packet);
        for (RWS::CAttributeCommandIterator it(packet, "cWorldManager"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    unsigned int ms = (unsigned int)(value * 1000.0f);
                    if (ms <= 1)
                        ms = 1;
                    m_nFadeInTime_ms = ms;
                }
                break;
            case 1:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    unsigned int ms = (unsigned int)(value * 1000.0f);
                    if (ms <= 1)
                        ms = 1;
                    m_nFadeOutTime_ms = ms;
                }
                break;
            case 2:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_fOffScreenPriorityPenalty = value;
                }
                break;
            }
        }
    }

    // CD2 0x8280A390: clear the range walk's "collision loaded" flag when a nearby block lacks it.
    void cWorldManager::TestForCollision_Callback(cStaticEnvironment *pEnvBlock, void *pData)
    {
        bool *pbCollisionLoaded = static_cast<bool *>(pData);
        if (*pbCollisionLoaded && !pEnvBlock->HasNGBFlags(1))
            *pbCollisionLoaded = false;
    }

    // CD2 0x8280A450: append the block and its physical resource to a teleport resource list.
    void cWorldManager::AddEnvBlockToTeleportList_Callback(cStaticEnvironment *pEnvBlock, void *pData)
    {
        cTPResList *pList = static_cast<cTPResList *>(pData);
        tTeleportResource Resource;
        Resource.pEnvBlock = pEnvBlock;
        Resource.pResource = pEnvBlock->m_apResources[0];
        Resource.bMandatory = true;
        pList->push_back(Resource);
    }
}
