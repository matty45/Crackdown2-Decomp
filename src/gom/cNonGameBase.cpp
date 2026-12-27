// Script registrar source ownership: CD2 initializer 0x82FD6D78 names cNonGameBase,
// and cleanup 0x8303FDA0 destroys the same descriptor. Shared interface names are ours.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/non_game_base.h"
#include "fun_runtime/vec2.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/inheritance_registrar.h"
#include "rws/classfactory.h"
#include "gom/proto_registrar.h"
#include "cd2/memory.h"
#include "gom/cGameImportanceScriptRegistration.h"
#include "gom/manager.h"
#include "AI/Squad.h"
#include "Activity/cActivityManager.h"
#include "Activity/cActivityVolume.h"
#include "Activity/cSpawnPointBase.h"
#include "GameManagement/cGameMode.h"
#include "GameManagement/cGameModeManager.h"
#include "unknown/cScriptManager.h"

    const char *cGameImportanceScriptRegistration::RetName() const
    {
        return "eGameImportance";
    }

    const char *cNonGameBase::RetProtoTypeName() const
    {
        if (m_pPrototype)
            return m_pPrototype->m_pName;
        return RetClassName();
    }

    Fun_Runtime::Vec3 cNonGameBase::RetCentre() const
    {
        return RetPosition();
    }

    Fun_Runtime::Vec3 cNonGameBase::RetLinearVelocity() const
    {
        const Fun_Runtime::Vec3 &vVelocity = RetLinearVelocityRef();
        return Fun_Runtime::Vec3(vVelocity.x, vVelocity.y, vVelocity.z);
    }

    void cNonGameBase::ScriptForcePosition(Fun_Runtime::Vec3 Pos)
    {
        ForcePosition(Pos);
    }

    void cNonGameBase::ScriptForceTransform(Fun_Runtime::Mtx mTransform)
    {
        ForceTransform(mTransform);
    }

    void cNonGameBase::Teleport(Fun_Runtime::OldVec3 Pos)
    {
        Fun_Runtime::Vec3 vPos;
        vPos.Set(Pos.x, Pos.y, Pos.z);
        Teleport(vPos);
    }

    Fun_Runtime::cClass &cNonGameBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x3EE, "cNonGameBase", 0x7C);
        return *descriptor;
    }

namespace Fun_Runtime
{
    // CD2 0x82653078: cNonGameBase's script methods.
    template <>
    void cScriptTypeRegistrar<cNonGameBase>::RegisterMethods()
    {
        m_lMethods.push_back(CreateConstScriptMethod("RetProtoTypeName", &cNonGameBase::RetProtoTypeName));
        m_lMethods.push_back(CreateScriptMethod("Teleport",
            static_cast<void (cNonGameBase::*)(OldVec3)>(&cNonGameBase::Teleport)));
        m_lMethods.push_back(CreateScriptMethod("ForcePosition", &cNonGameBase::ScriptForcePosition));
        m_lMethods.push_back(CreateScriptMethod("ForceTransform", &cNonGameBase::ScriptForceTransform));
        m_lMethods.push_back(CreateScriptMethod("SetGameImportance", &cNonGameBase::SetGameImportance));
        m_lMethods.push_back(CreateScriptMethod("RetGameImportance", &cNonGameBase::RetGameImportance));
        m_lMethods.push_back(CreateScriptMethod("IsInsideAnyActivityVolume",
            &cNonGameBase::IsInsideAnyActivityVolume));
        m_lMethods.push_back(CreateScriptMethod("RetUniqueID", &cNonGameBase::RetUniqueID));
        m_lMethods.push_back(CreateConstScriptMethod("RetOwner", &cNonGameBase::RetOwner));
        m_lMethods.push_back(CreateConstScriptMethod("IsAlive", &cNonGameBase::IsAlive));
        m_lMethods.push_back(CreateConstScriptMethod("IsInPhysicalState", &cNonGameBase::IsInPhysicalState));
        m_lMethods.push_back(CreateConstScriptMethod("RetCentre", &cNonGameBase::RetCentre));
        m_lMethods.push_back(CreateConstScriptMethod("RetLinearVelocity", &cNonGameBase::RetLinearVelocity));
        m_lMethods.push_back(CreateConstScriptMethod("RetSpeedSquared", &cNonGameBase::RetSpeedSquared));
    }
}

    const Fun_Runtime::cClass *cNonGameBase::ms_pcNonGameBaseClass = &cNonGameBase::StaticCreateClass();

    static Fun_Runtime::cInheritanceRegistrar cNonGameBasecScriptHostInheritRegistrar(
        cNonGameBase::StaticCreateClass(), Fun_Runtime::cScriptHost::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cNonGameBaseRegistrar(
        "cNonGameBase", cNonGameBase::MakeNew, 0x7C, false);

    static GOM::cProtoRegistrar cNonGameBaseSpawningRegistrar(
        cNonGameBase::StaticCreateClass(), cNonGameBase::SpawnFromPrototype);

    static Fun_Runtime::cScriptTypeRegistrar<cNonGameBase> cNonGameBaseScriptRegistrar(
        "cNonGameBase", "cScriptHost");

    const Fun_Runtime::cClass &cNonGameBase::RetClass() const
    {
        return *ms_pcNonGameBaseClass;
    }

    Fun_Runtime::Vec3 cNonGameBase::RetPosition() const
    {
        return RetScriptPosition();
    }

    // CD2 0x82FD6DD0: enum object at 0x8383ABB4, table 0x8212CF1C.
    static cGameImportanceScriptRegistration g_cGameImportanceScriptRegistration;

    // RuffKing's statement order, with CD2's extra fields where its constructor stores them.
    inline void cNonGameBase::ConstructCommon()
    {
        m_pPrototype = 0;
        m_pPreallocatedBlock = 0;
        m_pOwner = 0;
        m_pSpawner = 0;
        m_pSquad = 0;
        m_nNGBFlags = 0;
        m_pPrincipalType = 0;
        m_nUniqueID = 0;
        m_n68 = -1;
        m_nGameImportance = eGI_Default;
        m_fPriority = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_f70 = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_pFirstChild = 0;
        m_pNextSibling = 0;
        m_nAVFlags = 4;
        m_n74 = 0;
        m_nAVCount = 0;
        m_bCanPersist = true;
        m_n7A = 0;
    }

    cNonGameBase::cNonGameBase()
    {
        ConstructCommon();
    }

    cNonGameBase::~cNonGameBase()
    {
    }

    bool cNonGameBase::Init(GOM::cObjectPrototype *pPrototype, const Fun_Runtime::Mtx &mTransform)
    {
        if (Init(pPrototype) == Ret_OK)
        {
            ForceTransform(mTransform);
            return true;
        }
        return false;
    }

    Fun_Runtime::RetVal cNonGameBase::Init(GOM::cObjectPrototype *pPrototype)
    {
        Fun_Runtime::RetVal nResult = Ret_OK;
        m_pPrototype = pPrototype;
        if (pPrototype)
            GOM::RegisterGameObject(this);
        if (!RetUniqueID())
            AutoAssignUniqueID();
        return nResult;
    }

    Fun_Runtime::RetVal cNonGameBase::Init(const RWS::CAttributePacket &)
    {
        Fun_Runtime::RetVal nResult = Ret_OK;
        m_pPrototype = 0;
        AutoAssignUniqueID();
        return nResult;
    }

    Fun_Runtime::RetVal cNonGameBase::Term()
    {
        unknown::cScriptManager *pScriptManager = unknown::cScriptManager::GetScriptManager();
        if (pScriptManager && pScriptManager->RetLuaState())
            RemoveFromInstanceTable(pScriptManager->RetLuaState());
        if (!(RetClass() == Fun_Runtime::cClass_NONE) && GOM::g_pGameObjectManager && m_pPrototype)
            GOM::UnRegisterGameObject(this);
        NullifySafeDeletablePointers();
        Activity::cActivityManager::RetActivityManager().RemoveFromActivityVolumes(this, m_nAVFlags);
        m_n74 = 0;
        m_nAVFlags = 4;
        m_nAVCount = 0;
        m_nUniqueID = -1;
        m_bCanPersist = true;
        m_n7A = 0;
        SetOwner(0);
        while (m_pFirstChild)
            RemoveChild(m_pFirstChild);
        if (m_pSquad)
            SetSquad(0);
        if (m_pSpawner)
            SetSpawner(0);
        return Ret_OK;
    }

    Fun_Runtime::RetVal cNonGameBase::TermForReuse()
    {
        cNonGameBase::Term();
        return Ret_OK;
    }

    Fun_Runtime::RetVal cNonGameBase::Reinitialise(const Fun_Runtime::Mtx &mTransform)
    {
        ForceTransform(mTransform);
        return cNonGameBase::Init(m_pPrototype);
    }

    Fun_Runtime::RetVal cNonGameBase::Slot37()
    {
        return Ret_FAIL;
    }

    void cNonGameBase::AutoAssignUniqueID()
    {
        SetUniqueID(GOM::RetNextUniqueID());
    }

    bool cNonGameBase::EnterPhysicalState()
    {
        if (!IsInPhysicalState())
        {
            if (m_pPrototype)
                HandlePhysicalResources(m_pPrototype);
            if (m_pPrototype && !(m_pPrototype->RetResourceState() & eRes_Physical))
                return false;
            m_nNGBFlags |= 1;
        }
        return true;
    }

    void cNonGameBase::LeavePhysicalState()
    {
        m_nNGBFlags &= ~1;
        if (m_pOwner)
            m_pOwner->LeaveChildPhysicalState(this);
    }

    void cNonGameBase::LeaveChildPhysicalState(cNonGameBase *pChild)
    {
        if (RetOwner())
            RetOwner()->LeaveChildPhysicalState(pChild);
    }

    bool cNonGameBase::CanEnterPhysicalState()
    {
        return !IsInPhysicalState();
    }

    bool cNonGameBase::EnterRenderableState(eResourcesType)
    {
        if (m_pPrototype)
            HandleRenderableResources(m_pPrototype);
        if (m_pPrototype && !(m_pPrototype->RetResourceState() & eRes_Render_LOD1) &&
            !(m_pPrototype->RetResourceState() & eRes_Render_LOD2) &&
            !(m_pPrototype->RetResourceState() & eRes_Render_LOD3))
            return false;
        m_nNGBFlags |= 2;
        return true;
    }

    void cNonGameBase::LeaveRenderableState()
    {
        m_nNGBFlags &= ~2;
        if (m_pOwner)
            m_pOwner->LeaveChildRenderableState(this);
    }

    void cNonGameBase::LeaveChildRenderableState(cNonGameBase *pChild)
    {
        if (RetOwner())
            RetOwner()->LeaveChildRenderableState(pChild);
    }

    // RuffKing walks the new owner's tree after storing it, to assert that it holds no loop. CD2's build drops the
    // assertion's message and keeps the walk.
    void cNonGameBase::SetOwner(cNonGameBase *pOwner)
    {
        if (m_pOwner != pOwner)
        {
            if (m_pOwner)
                m_pOwner->RemoveChild(this);
            m_pOwner = pOwner;
            cNonGameBase *apStack[32] = { this };
            unsigned char nStackSize = 1;
            do
            {
                cNonGameBase *pCurrent = apStack[--nStackSize];
                if (pCurrent->m_pFirstChild)
                    apStack[nStackSize++] = pCurrent->m_pFirstChild;
                if (pCurrent->m_pNextSibling)
                    apStack[nStackSize++] = pCurrent->m_pNextSibling;
            } while (nStackSize);
            if (pOwner)
                pOwner->AddChild(this);
        }
    }

    // inline: CD2 has no copy of its own and expands it in SetOwner, which a build with /Ob1 does only for a function
    // declared inline. The counts before and after are RuffKing's, for an assertion.
    inline void cNonGameBase::AddChild(cNonGameBase *pChildToAdd)
    {
        unsigned char nNumChildrenPre = 0;
        for (cNonGameBase *pChild = m_pFirstChild; pChild; pChild = pChild->m_pNextSibling)
            nNumChildrenPre++;
        if (m_pFirstChild)
        {
            cNonGameBase *pCurrChild = m_pFirstChild;
            for (int i = 0; i < 1000; i++)
            {
                if (pCurrChild == pChildToAdd)
                    break;
                if (!pCurrChild->m_pNextSibling)
                {
                    pChildToAdd->m_pOwner = this;
                    pCurrChild->m_pNextSibling = pChildToAdd;
                    break;
                }
                pCurrChild = pCurrChild->m_pNextSibling;
            }
        }
        else
        {
            pChildToAdd->m_pOwner = this;
            m_pFirstChild = pChildToAdd;
        }
        unsigned char nNumChildrenPost = 0;
        for (cNonGameBase *pChild = m_pFirstChild; pChild; pChild = pChild->m_pNextSibling)
            nNumChildrenPost++;
    }

    // The empty walks count the children before and after for an assertion that CD2's build drops (RuffKing's still has
    // it, comparing the two); a list of more than 1000 is taken to be broken.
    void cNonGameBase::RemoveChild(cNonGameBase *pChildToRemove)
    {
        unsigned char nNumChildrenPre = 0;
        for (cNonGameBase *pChild = m_pFirstChild; pChild; pChild = pChild->m_pNextSibling)
            nNumChildrenPre++;
        if (m_pFirstChild)
        {
            if (m_pFirstChild == pChildToRemove)
            {
                m_pFirstChild = m_pFirstChild->m_pNextSibling;
                pChildToRemove->m_pOwner = 0;
                pChildToRemove->m_pNextSibling = 0;
            }
            else
            {
                cNonGameBase *pCurrChild = m_pFirstChild;
                for (int i = 0; i < 1000; i++)
                {
                    if (!pCurrChild->m_pNextSibling)
                        break;
                    if (pCurrChild->m_pNextSibling == pChildToRemove)
                    {
                        pCurrChild->m_pNextSibling = pCurrChild->m_pNextSibling->m_pNextSibling;
                        pChildToRemove->m_pOwner = 0;
                        pChildToRemove->m_pNextSibling = 0;
                        break;
                    }
                    pCurrChild = pCurrChild->m_pNextSibling;
                }
            }
        }
        unsigned char nNumChildrenPost = 0;
        for (cNonGameBase *pChild = m_pFirstChild; pChild; pChild = pChild->m_pNextSibling)
            nNumChildrenPost++;
    }

    void cNonGameBase::SetSpawner(Activity::cSpawnPointBase *pSpawner)
    {
        if (!pSpawner)
        {
            if (m_pSpawner)
            {
                m_pSpawner->SetSpawnedObject(0);
                m_pSpawner = 0;
            }
        }
        else
        {
            m_pSpawner = pSpawner;
            pSpawner->SetSpawnedObject(this);
        }
    }

    // The squad's and the object's IDs are read for a message that CD2's build drops.
    void cNonGameBase::SetSquad(AI::Squad *pSquad)
    {
        if (!pSquad)
        {
            AI::Squad *pOldSquad = m_pSquad;
            if (pOldSquad)
            {
                RetUniqueID();
                pOldSquad->RetUniqueID();
                pOldSquad->NotifyDeleting(this);
                m_pSquad = 0;
            }
        }
        else if (!pSquad->IsDeletingMembers())
        {
            m_pSquad = pSquad;
            pSquad->AddMember(this);
        }
    }

    // The body of RuffKing's cActivityManager::Persist: only the campaign keeps objects.
    void cNonGameBase::Persist(Activity::ePersistenceType nType)
    {
        Activity::cActivityManager &ActivityManager = Activity::cActivityManager::RetActivityManager();
        if (m_bCanPersist && GameManagement::RetGameModeManager()->RetCurrentGameMode() &&
            GameManagement::RetGameModeManager()->RetCurrentGameMode()->RetType() == GameManagement::eGM_Campaign)
            ActivityManager.RetPersistenceManager().AddPersistingObject(this, nType);
    }

    bool cNonGameBase::IsInsideAnyActivityVolume()
    {
        Activity::cActivityVolumeManager &AVManager =
            Activity::cActivityManager::RetActivityManager().RetActivityVolumeManager();
        Fun_Runtime::Vec3 vPosition = RetScriptPosition();
        return AVManager.IsPointInsideAnyActivityVolume(vPosition);
    }

    unsigned char cNonGameBase::RetResourceState()
    {
        if (m_pPrototype)
            return m_pPrototype->RetResourceState();
        return eRes_All;
    }

    void cNonGameBase::SetInActivityVolume(const Activity::cActivityVolume *pVolume, bool bInVolume)
    {
        m_nAVFlags &= ~4;
        int nVolumeFlag = 1 << pVolume->RetAVID();
        if (bInVolume)
        {
            m_nAVFlags |= nVolumeFlag;
            if (pVolume->HasFlags(Activity::cActivityVolume::eAVF_VALID))
                m_n74 |= nVolumeFlag;
        }
        else
        {
            m_nAVFlags &= ~nVolumeFlag;
            m_n74 &= ~nVolumeFlag;
        }
        m_nAVCount = 0;
        for (unsigned int nFlags = m_nAVFlags; nFlags; nFlags >>= 1)
            m_nAVCount += nFlags & 1;
    }

    bool cNonGameBase::IsInActivityVolume(const Activity::cActivityVolume *pVolume)
    {
        return (m_nAVFlags & (1 << pVolume->RetAVID())) > 0;
    }

    bool cNonGameBase::TestIsWithinRadius(Fun_Runtime::Vec2 vPos, float fRadiusSq)
    {
        Fun_Runtime::Vec3 vPosition = RetScriptPosition();
        float fX = vPosition.x - vPos.x;
        float fZ = vPosition.z - vPos.y;
        return fX * fX + fZ * fZ <= fRadiusSq;
    }

    cNonGameBase::cNonGameBasePrototype::cNonGameBasePrototype(const RWS::CAttributePacket &packet)
        : GOM::cObjectPrototype(packet)
    {
        m_InstanceId = packet.GetInstanceId();
        GOM::RegisterPrototype(this);
    }

    Fun_Runtime::RetVal cNonGameBase::cNonGameBasePrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
