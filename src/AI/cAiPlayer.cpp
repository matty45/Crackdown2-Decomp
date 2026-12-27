// AI/cAiPlayer.cpp. Names and layouts: include/AI/cAiPlayer.h. Some functions in this file's range belong to other
// classes: the linker folded identical getters and kept the copies from this object (Sim::cTimeOfDay::RetPhase,
// AI::cAiTargetInfo::IsPrimaryFireBlocked / IsTargetVisible, AI::cAIEvent::RetSource, AI::cObjectInstigatorEvent::
// RetInstigator, AI::cDamageTakenEvent::RetInstigator; their headers give the evidence).
// Not named yet:
//   - SetFields4F8 (0x823E92B8) and m_n4F8/m_n4FC/m_n500 are unnamed (slot 125 of cAiPlayer vtable).
//   - RetConstantC8 (0x823E7B30) is slot 26 of the vtable 0x820FB114, whose object 0x82377190 builds; its class is not
//     known.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cCharacterEntityIF.h"
#include "AI/cAiPlayer.h"
#include "AI/cAIEventManager.h"
#include "Vehicle/cVehicle.h"
#include "AI/cMapStatusScriptRegistration.h"
#include "AI/cEnemyStatusScriptRegistration.h"
#include "UI/Map.h"
#include "AI/cTriggerEventFlagsScriptRegistration.h"
#include "rws/classfactory.h"
#include "AI/AIUtil.h"
#include "AI/cAiTargetInfo.h"
#include "AI/cAIEvent.h"
#include "AI/cDamageTakenEvent.h"
#include "AI/cObjectInstigatorEvent.h"
#include "AI/cShotsCounterEvent.h"
#include "AI/cAttackedEvent.h"
#include "AI/cVocalEvent.h"
#include "AI/cPainVocalEvent.h"
#include "AI/cDangerVocalEvent.h"
#include "AI/cGrenadeVocalEvent.h"
#include "Audio/GameAudioUtil.h"
#include "Sim/cTimeOfDay.h"
#include "cd2/memory.h"
#include "lua/lua.h"
#include <new>

namespace Fun_Runtime
{
    // CD2 0x823E7CE0: cAIPlayer's script methods.
    template <>
    void cScriptTypeRegistrar<AI::cAiPlayer>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("SetMapStatus", &AI::cAiPlayer::SetMapStatus));
        m_lMethods.push_back(CreateScriptMethod("SetShotsRemaining", &AI::cAiPlayer::SetShotsRemaining));
        m_lMethods.push_back(CreateScriptMethod("SetInterestingObjectPriority",
            &AI::cAiPlayer::SetInterestingObjectPriority));
        m_lMethods.push_back(CreateConstScriptMethod("RetInterestingObjectPriority",
            &AI::cAiPlayer::RetInterestingObjectPriority));
        m_lMethods.push_back(CreateScriptMethod("SetInterestingObjectReactionEnabled",
            &AI::cAiPlayer::SetInterestingObjectReactionEnabled));
        m_lMethods.push_back(CreateConstScriptMethod("IsInterestingObjectReactionEnabled",
            &AI::cAiPlayer::IsInterestingObjectReactionEnabled));
        m_lMethods.push_back(CreateScriptMethod("RecallDamageCaused", &AI::cAiPlayer::RecallDamageCaused));
        m_lMethods.push_back(CreateScriptMethod("SetTriggerEventFlags", &AI::cAiPlayer::SetTriggerEventFlags));
        m_lMethods.push_back(CreateScriptMethod("CanSwitchToEnemy", &AI::cAiPlayer::CanSwitchToEnemy));
        m_lMethods.push_back(CreateScriptMethod("SetEnemy", &AI::cAiPlayer::SetEnemy));
        m_lMethods.push_back(CreateScriptMethod("ClearEnemy", &AI::cAiPlayer::ClearEnemy));
        m_lMethods.push_back(CreateScriptMethod("IsFriendlyFire",
            static_cast<bool (AI::cAiPlayer::*)(CHARACTER::cCharacterInterface *)>(
                &AI::cAiPlayer::IsFriendlyFire)));
        m_lMethods.push_back(CreateScriptMethod("IsSoundSuspicious", &AI::cAiPlayer::IsSoundSuspicious));
        m_lMethods.push_back(CreateScriptMethod("IsCorpseSuspicious", &AI::cAiPlayer::IsCorpseSuspicious));
        m_lMethods.push_back(CreateScriptMethod("IsDamageToVehicleAnAttack",
            &AI::cAiPlayer::IsDamageToVehicleAnAttack));
        m_lMethods.push_back(CreateConstScriptMethod("RetOwnedVehicle", &AI::cAiPlayer::RetOwnedVehicle));
        m_lMethods.push_back(CreateScriptMethod("SetOwnedVehicle", &AI::cAiPlayer::SetOwnedVehicle));
        m_lMethods.push_back(CreateScriptMethod("SetFriendlyFireTolerance", &AI::cAiPlayer::SetFriendlyFireTolerance));
        m_lMethods.push_back(CreateScriptMethod("SetCombatFriendlyFireTolerance",
            &AI::cAiPlayer::SetCombatFriendlyFireTolerance));
    }
}

Fun_Runtime::cScriptTypeRegistrar<AI::cAiPlayer> g_cAiPlayer("cAIPlayer", "cCharacterEntityIF");     // global at 0x83803448

namespace AI
{
    AIDamageCache::AIDamageCache()
    {
        Flush();
    }

    cAiPlayer::cAiPlayer()
        : m_pUnknown5A0(0), m_pUnknown5A4(0), m_pUnknown5A8(0), m_pUnknown5AC(0), m_pUnknown5B0(0), m_pUnknown5B4(0),
          m_pUnknown5B8(0), m_pUnknown5BC(0), m_pUnknown5C0(0), m_pUnknown5C4(0), m_pUnknown5C8(0), m_pUnknown5CC(0),
          m_pUnknown5D0(0), m_nUnknown5D4(0), m_fFriendlyFireTolerance(0.3f), m_fCombatFriendlyFireTolerance(1.0f),
          m_fUnknown600(20.0f), m_fUnknown604(20.0f), m_fUnknown608(0.0f), m_nMapStatus(kMS_Passive), m_nUnknown610(0),
          m_nShotsRemaining(0), m_bInterestingObjectReactionEnabled(true), m_nInterestingObjectPriority(2),
          m_bUnknown618(false), m_bUnknown619(false), m_bUnknown61A(false), m_nEnemyStatus(0)
    {
        UI::Map::AddAiMarker(this);
        Audio::ScopedProfile profile("cAiPlayer");
        Ext_828396F8(this);
    }

    // CD2 0x823E78A8: the class factory builds the prototype.
    RWS::CAttributeHandler *cAiPlayer::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAiPlayerPrototype(packet);
    }

    RWS::CAttributeHandler *cAiPlayer::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cAiPlayer;
        return 0;
    }

    // CD2 0x82F604A8 initializes the descriptor at 0x8380343C through StaticCreateClass.
    const Fun_Runtime::cClass *cAiPlayer::ms_pcAiPlayerClass = &cAiPlayer::StaticCreateClass();

    Fun_Runtime::cClass &cAiPlayer::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cAiPlayerClass = new Fun_Runtime::cClass(5, "cAiPlayer", 0x620);
        return *cAiPlayerClass;
    }

    const Fun_Runtime::cClass &cAiPlayer::RetClass() const
    {
        return *ms_pcAiPlayerClass;
    }

    bool cAiPlayer::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAiPlayerClass->IsA(c);
    }

    const char *cAiPlayer::RetClassName() const
    {
        return "cAiPlayer";
    }

    const Fun_Runtime::cScriptTypeRegistration *cAiPlayer::RetScriptTypeRegistration() const
    {
        return &g_cAiPlayer;
    }

    const char *cTriggerEventFlagsScriptRegistration::RetName() const
    {
        return "eTriggerEventFlags";
    }

    const char *cEnemyStatusScriptRegistration::RetName() const
    {
        return "eEnemyStatus";
    }

    const char *cMapStatusScriptRegistration::RetName() const
    {
        return "eMapStatus";
    }

    void cAiPlayer::SetMapStatus(unsigned int nMapStatus)
    {
        m_nMapStatus = (etMapStatus)nMapStatus;
    }

    void cAiPlayer::SetFriendlyFireTolerance(float fTolerance)
    {
        m_fFriendlyFireTolerance = fTolerance;
    }

    void cAiPlayer::SetCombatFriendlyFireTolerance(float fTolerance)
    {
        m_fCombatFriendlyFireTolerance = fTolerance;
    }

    bool cAiPlayer::IsInterestingObjectReactionEnabled() const
    {
        return m_bInterestingObjectReactionEnabled;
    }

    void cAiPlayer::SetInterestingObjectReactionEnabled(bool bEnabled)
    {
        m_bInterestingObjectReactionEnabled = bEnabled;
    }

    unsigned char cAiPlayer::RetInterestingObjectPriority() const
    {
        return m_nInterestingObjectPriority;
    }

    void cAiPlayer::SetInterestingObjectPriority(unsigned char nPriority)
    {
        m_nInterestingObjectPriority = nPriority;
    }

    void cAiPlayer::SetShotsRemaining(unsigned short nShots)
    {
        m_nShotsRemaining = nShots;
    }

    cNonGameBase *cAiPlayer::RetOwnedVehicle() const
    {
        return m_pOwnedVehicle.m_pPtr ? static_cast<cNonGameBase *>(m_pOwnedVehicle.m_pPtr) : 0;
    }

    Fun_Runtime::cScriptHost *cAIEvent::RetSource() const
    {
        return m_pSource;
    }

    cCharacterEntityIF *cObjectInstigatorEvent::RetInstigator()
    {
        return m_pInstigator;
    }

    const Fun_Runtime::cScriptTypeRegistration *cShotsCounterEvent::RetScriptTypeRegistration() const
    {
        return &g_cShotsCounterEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cAttackedEvent::RetScriptTypeRegistration() const
    {
        return &g_cAttackedEvent;
    }

    float RetRandomRange(float fMin, float fMax)
    {
        return CHARACTER::gRandGen.FRand(fMin, fMax);
    }

    const Fun_Runtime::cScriptTypeRegistration *cVocalEvent::RetScriptTypeRegistration() const
    {
        return &g_cVocalEvent;
    }

    int cAiPlayer::RetConstantC8()
    {
        return 0xC8;
    }

    const Fun_Runtime::cScriptTypeRegistration *cPainVocalEvent::RetScriptTypeRegistration() const
    {
        return &g_cPainVocalEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cDangerVocalEvent::RetScriptTypeRegistration() const
    {
        return &g_cDangerVocalEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cGrenadeVocalEvent::RetScriptTypeRegistration() const
    {
        return &g_cGrenadeVocalEvent;
    }

    cCharacterEntityIF *cDamageTakenEvent::RetInstigator()
    {
        return m_pInstigator;
    }

    bool cAiTargetInfo::IsPrimaryFireBlocked() const
    {
        return m_bPrimaryFireBlocked;
    }

    bool cAiTargetInfo::IsTargetVisible() const
    {
        return m_bVisible;
    }
}

namespace Sim
{
    float cTimeOfDay::RetPhase()
    {
        return m_fPhase;
    }
}

namespace AI
{
    void cAiPlayer::vf69()
    {
        cCharacterEntityIF::vf69();
        m_pAIEntity->vf5();
        RetCharacter()->m_flags2815 |= 0x10;
        RetCharacter()->m_flags2815 &= ~0x40;
        m_nGang = static_cast<cAiPlayerPrototype *>(m_pPrototype)->m_nGang;
    }

    float cAiPlayer::RecallDamageCaused(CHARACTER::cCharacter *pCharacter)
    {
        return m_DamageCache.Read(pCharacter);
    }

    void cAiPlayer::vf84()
    {
        cCharacterEntityIF::vf84();
    }

    void cAiPlayer::SetFields4F8(int v, int w)
    {
        m_n4F8 = v;
        m_n4FC = v;
        m_n500 = w;
    }

    // CD2 0x823E9BC8 is a four-byte branch to the out-of-line body at 0x8221B138 (order-list region); the linker left
    // the stub at the member's original address and moved the body. Forwarding reproduces the branch without inventing
    // a base override: the body uses cAiPlayer's own fields and RecallDamageCaused, so it is this member, not a base's.
    void cAiPlayer::SubscribeOwnedVehicle(Vehicle::cVehicle *pVehicle)
    {
        m_pOwnedVehicle = pVehicle;
        m_pUnknown5C8 = SubscribeImmediate(0xC, m_pOwnedVehicle, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5CC = SubscribeImmediate(0x65, m_pOwnedVehicle, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5D0 = SubscribeImmediate(0x91, m_pOwnedVehicle, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
    }

    void cAiPlayer::SetOwnedVehicle(Vehicle::cVehicle *pVehicle)
    {
        if (m_pOwnedVehicle != pVehicle)
        {
            ClearEventSubscriptions();
            if (pVehicle)
                SubscribeOwnedVehicle(pVehicle);
        }
    }

    void cAiPlayer::ClearEventSubscriptions()
    {
        if (m_pUnknown5C8)
            m_pUnknown5C8 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5C8);
        if (m_pUnknown5CC)
            m_pUnknown5CC = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5CC);
        if (m_pUnknown5D0)
            m_pUnknown5D0 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5D0);
        m_pOwnedVehicle = 0;
    }

    void cAiPlayer::SetEnemy(CHARACTER::cCharacter *pEnemy, unsigned int nEnemyFlags)
    {
        m_pUnknown5E8 = pEnemy;
        if (m_nEnemyStatus == nEnemyFlags)
            return;
        m_nEnemyStatus = nEnemyFlags;
        if (m_nEnemyStatus == 5)
            m_fUnknown608 = RetGameTime();
    }

    void cAiPlayer::ClearEnemy()
    {
        m_pUnknown5E8 = 0;
        m_nEnemyStatus = 0;
    }

    void cAiPlayer::SubscribeAll()
    {
        if (m_bUnknown61A)
            return;
        m_pUnknown5A0 = SubscribeImmediate(0xD, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5A4 = SubscribeImmediate(0xC, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5A8 = SubscribeImmediate(0x8, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5AC = SubscribeImmediate(0xA, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5B0 = SubscribeImmediate(0xB, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5B4 = SubscribeImmediate(0x15, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5BC = SubscribeImmediate(0x69, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5B8 = SubscribeImmediate(0x68, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5C0 = SubscribeImmediate(0x6B, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_pUnknown5C4 = SubscribeImmediate(0xF, this, Fun_Runtime::g_GlobalConstants.CONST_INT_0);
        m_bUnknown61A = true;
    }

    void cAiPlayer::UnsubscribeAll()
    {
        if (m_bUnknown61A)
        {
            m_pUnknown5A0 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5A0);
            m_pUnknown5A4 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5A4);
            m_pUnknown5A8 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5A8);
            m_pUnknown5AC = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5AC);
            m_pUnknown5B0 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5B0);
            m_pUnknown5B4 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5B4);
            m_pUnknown5BC = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5BC);
            m_pUnknown5B8 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5B8);
            m_pUnknown5C0 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5C0);
            m_pUnknown5C4 = cAIEventManager::ms_pEventManager->Unsubscribe(m_pUnknown5C4);
            m_bUnknown61A = false;
        }
    }

    bool cAiPlayer::CanSwitchToEnemy(CHARACTER::cCharacter *pNewEnemy, unsigned int)
    {
        return Ext_8221B138(this, pNewEnemy);
    }

    bool cAiPlayer::IsDamageToVehicleAnAttack(CHARACTER::cCharacterInterface *pCharacter, unsigned int nDamageType)
    {
        if (!pCharacter || !pCharacter->IsAlive())
            return false;
        if (nDamageType >= 3 && nDamageType <= 4)
            return IsEnemy(pCharacter);
        return !IsFriendlyFire(pCharacter, RetFriendlyFireTolerance(pCharacter));
    }

    bool cAiPlayer::IsFriendlyFire(CHARACTER::cCharacterInterface *pAttacker)
    {
        return IsFriendlyFire(pAttacker, RetFriendlyFireTolerance(pAttacker));
    }

    float cAiPlayer::RetFriendlyFireTolerance(CHARACTER::cCharacterInterface *pEntity)
    {
        if (m_nEnemyStatus == 0 || m_nEnemyStatus == 1)
            return m_fFriendlyFireTolerance;
        if (m_pUnknown5E8 == static_cast<cNonGameBase *>(pEntity->RetCharacter()))
            return 0.0f;
        return m_fCombatFriendlyFireTolerance;
    }

    bool cAiPlayer::IsCorpseSuspicious(cCharacterEntityIF *pEntity)
    {
        bool bSuspicious = pEntity && IsFriend(pEntity) && pEntity->m_pKiller
            && pEntity->m_pKiller->IsAlive() && IsEnemy(pEntity->m_pKiller);
        return bSuspicious;
    }

    bool cAiPlayer::IsSoundSuspicious(cCharacterEntityIF *pInstigator)
    {
        // The one-argument IsVisible: CD2 expands its body here (the target's conversion comes before the date's address).
        bool bSuspicious = pInstigator && IsEnemy(pInstigator) && pInstigator->IsAlive() && !IsVisible(pInstigator);
        return bSuspicious;
    }

    Fun_Runtime::RetVal cAiPlayer::cAiPlayerPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    void cAiPlayer::cAiPlayerPrototype::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        cNonGameBase::cNonGameBasePrototype::HandleAttributes(attr);
        for (RWS::CAttributeCommandIterator it(attr, "cAiPlayer"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
            {
                RWS::RWSGUID guid = it->GetAs_RWSGUID();
                m_pPrototype70 = GOM::FindPrototypeById(guid);
                break;
            }
            case 1:
            {
                RWS::RWSGUID guid = it->GetAs_RWSGUID();
                m_pPrototype74 = GOM::FindPrototypeById(guid);
                break;
            }
            case 2:
                switch (it->GetAs_Int32())
                {
                case 0: m_nGang = 0; break;
                case 1: m_nGang = 1; break;
                case 2: m_nGang = 2; break;
                case 3: m_nGang = 3; break;
                }
                break;
            case 3:
                m_bUnknown7C = it->GetAs_bool();
                break;
            }
        }
    }

    const char *cAiPlayer::RetName() const
    {
        return m_pAIEntity->m_name;
    }

    void cAiPlayer::SetSpawner(Activity::cSpawnPointBase *pSpawner)
    {
        CHARACTER::cCharacter *character = RetCharacter();
        if (character)
            character->SetSpawner(pSpawner);
    }

    float cAiPlayer::RetPriority() const
    {
        return RetCharacter()->RetPriority();
    }

    bool cAiPlayer::IsInActivityVolume(const Activity::cActivityVolume *pVolume)
    {
        return RetCharacter()->IsInActivityVolume(pVolume);
    }

    bool cAiPlayer::IsManagedByActivityManager()
    {
        if (RetCharacter())
            return RetCharacter()->IsManagedByActivityManager();
        return true;
    }

    bool cAiPlayer::ShouldTriggerFootStepEvent()
    {
        if (RetCharacter()->RetLODLevel() <= 1)
        {
            float fTime = RetGameTime();
            if (m_fLastFootStepSoundTime < fTime - 10.0f)
            {
                m_fLastFootStepSoundTime = fTime;
                return true;
            }
        }
        return false;
    }

    bool cAiPlayer::ShouldTriggerBulletSoundEvent()
    {
        float fTime = RetGameTime();
        if (m_fLastBulletSoundTime < fTime - 3.0f)
        {
            m_fLastBulletSoundTime = fTime;
            return true;
        }
        return false;
    }

    void cMapStatusScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nPassive");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nPriority");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nHighPriority");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
    }

    static RWS::CClassFactory::CRegistrar cAiPlayerRegistrar(
        "cAiPlayer", cAiPlayer::MakeNew, 0x620, false);

    // CD2 0x82F604D0: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cAiPlayercCharacterEntityIFInheritRegistrar(
        AI::cAiPlayer::StaticCreateClass(), AI::cCharacterEntityIF::StaticCreateClass());

    // CD2 0x82F60588: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cAiPlayerSpawningRegistrar(
        cAiPlayer::StaticCreateClass(), cAiPlayer::SpawnFromPrototype);
    // CD2 0x82F60628 registers enum object 0x8380346C with table 0x820FB0F0.
    static cTriggerEventFlagsScriptRegistration g_cTriggerEventFlagsScriptRegistration;

    // CD2 0x82F60670 registers enum object 0x83803470 with table 0x820FB0FC.
    static cEnemyStatusScriptRegistration g_cEnemyStatusScriptRegistration;

    // CD2 0x82F606B8 registers enum object 0x83803474 with table 0x820FB108.
    static cMapStatusScriptRegistration g_cMapStatusScriptRegistration;

}
