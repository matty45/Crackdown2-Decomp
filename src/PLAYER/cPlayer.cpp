// src/PLAYER/cPlayer.cpp
//
// Class: PLAYER::cPlayer. The recovered script accessors are defined below.
// The address range and ownership evidence are in config/splits.txt; RuffKing's object is cPlayer.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Player/cPlayer.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/PLAYER/cPlayer.cpp

// Not named yet: m_byteD99 and m_fEC4 have no script or reference name.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cCharacterEntityIF.h"
#include "PLAYER/cPlayer.h"
#include "GameManagement/cGameModeManager.h"
#include "GameManagement/cGameModeSession.h"
#include "PLAYER/cBreakoutInputScriptRegistration.h"
#include "unknown/cVirtualCamera.h"
#include "Cam/cCameraManager.h"
#include "lua/lua.h"
#include "rws/classfactory.h"
#include "rws/msg.h"
#include "cd2/memory.h"
#include <stddef.h>
#include <math.h>
#include <new>
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/static_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "GMan/cGameManager.h"
#include "AI/AIUtil.h"
#include "Input/cGameControlManager.h"
#include "Input/InputInitialisation.h"
#include "Trigger/cTriggerManager.h"
#include "CHARACTER/cGlobalControlsProfile.h"
#include "fun_runtime/interpolators.h"
#include "AI/cPlayerAIBreakoutAttemptEvent.h"
#include "AI/cDeadPlayerEvent.h"
#include "AI/cReincarnatedEvent.h"
#include "Vehicle/cVehicle.h"

// CD2 0x82839420 (outside the scaffolded files): applies an AI action-state id to the local player. The name is ours;
// vf128 calls it with 0xB, 0xC or 0xD.
void AI_ApplyPlayerActionState(int nState);


// CD2 helpers outside the scaffolded files: the inherited tick body and the skill-pickup manager's per-frame work.
// The manager methods and the no-argument statics are not named yet; the addresses are the evidence for these
// declarations.
void Ext_82360580(PLAYER::cPlayer *pPlayer, float fDeltaTime);
void Ext_82756918(ORB::cSkillPickupManager *pManager, float fDeltaTime);
void Ext_82203190(ORB::cSkillPickupManager *pManager, float fDeltaTime);
void Ext_82756590(ORB::cSkillPickupManager *pManager);
// Same declaration cAUMission.cpp uses for this address (its return value is ignored here).
namespace GameManagement { struct cEntityManager; }
GameManagement::cEntityManager *Ext_82760628();
void Ext_8275B990();
void Ext_82767258();

namespace Fun_Runtime
{
    // CD2 0x8271F230: cPlayer's script methods.
    template <>
    void cScriptTypeRegistrar<PLAYER::cPlayer>::RegisterMethods()
    {
        m_lStaticMethods.push_back(CreateStaticScriptMethod("RetLocalPlayer", m_pName, &PLAYER::cPlayer::RetLocalPlayer));
        m_lMethods.push_back(CreateScriptMethod("SetAIActive", &PLAYER::cPlayer::SetAIActive));
        m_lMethods.push_back(CreateConstScriptMethod("IsAIActive", &PLAYER::cPlayer::IsAIActive));
        m_lMethods.push_back(CreateScriptMethod("SetAITargeting", &PLAYER::cPlayer::SetAITargeting));
        m_lMethods.push_back(CreateConstScriptMethod("IsAITargeting", &PLAYER::cPlayer::IsAITargeting));
        m_lMethods.push_back(CreateScriptMethod("SetAutomaticAIBreakout", &PLAYER::cPlayer::SetAutomaticAIBreakout));
        m_lMethods.push_back(CreateConstScriptMethod("IsAutomaticAIBreakout", &PLAYER::cPlayer::IsAutomaticAIBreakout));
        m_lMethods.push_back(CreateConstScriptMethod("RetAutomaticAIBreakoutFlags",
            &PLAYER::cPlayer::RetAutomaticAIBreakoutFlags));
        m_lMethods.push_back(CreateScriptMethod("GatherNearestObjects", &PLAYER::cPlayer::GatherNearestObjects));
        m_lMethods.push_back(CreateScriptMethod("RetGatheredNearestObject",
            &PLAYER::cPlayer::RetGatheredNearestObject));
        m_lMethods.push_back(CreateConstScriptMethod("RetCameraPtr", &PLAYER::cPlayer::RetCameraPtr));
        m_lMethods.push_back(CreateConstScriptMethod("IsPlayingAMiniGame", &PLAYER::cPlayer::IsPlayingAMiniGame));
    }
}

namespace PLAYER
{
    // CD2's initializer 0x82FF3C38 calls StaticCreateClass and stores the result in 0x8384A818.
    const Fun_Runtime::cClass *cPlayer::ms_pcPlayerClass = &cPlayer::StaticCreateClass();

    const char *cBreakoutInputScriptRegistration::RetName() const
    {
        return "eBreakoutInput";
    }
}

// CD2 places these AI event getters (0x8271F168..0x8271F188) between cPlayer's own functions, so the AI block sits here.
namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cPlayerAIBreakoutAttemptEvent::RetScriptTypeRegistration() const
    {
        return &g_cPlayerAIBreakoutAttemptEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cDeadPlayerEvent::RetScriptTypeRegistration() const
    {
        return &g_cDeadPlayerEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cReincarnatedEvent::RetScriptTypeRegistration() const
    {
        return &g_cReincarnatedEvent;
    }
}

namespace PLAYER
{
    // CD2 0x8271F698: steps through one set of controls' response curve; only the calls are left of what it did with the
    // values. HandleControls (0x8223F520, 0x8224FF60) calls it when a debug flag (0x83800F7F) is set. The name is ours.
    void SampleControlCurve(int nControls)
    {
        for (float fInput = 0.0f; fInput <= 300.0f; fInput += 5.0f)
            Fun_Runtime::TimeInterp(fInput / 300.0f, CHARACTER::g_pGlobalControlsProfile->m_eCurveFunc[nControls]);
    }

    // CD2 0x8271F720 (cPlayer::FilterInput_Squared): the stick dead-zone curve's breakpoints and the
    // squared output at each. Descriptive names/values are ours; the values come from the target data.
    float cPlayer::FilterInput_Squared(float fInput)
    {
        static const float s_afFilterInputThresholds[6] = {0.0f, 5.0f, 6.0f, 90.0f, 110.0f, 150.0f};
        // Writable in CD2: the final return's operand order (value * scale) is the multiply of a table load the
        // compiler cannot fold as a constant, which a `const` table would not give.
        static float s_afFilterInputValues[6] = {0.0f, 5.0f, 10.0f, 30.0f, 90.0f, 230.0f};
        float fScale = 1.0f;
        if (fInput < 0.0f)
            fScale = -1.0f;
        const float *pValues = s_afFilterInputValues;
        float fAbs = fabsf(fInput);
        unsigned int i = 1;
        while (i < 6)
        {
            if (fAbs < s_afFilterInputThresholds[i])
            {
                float f = (fAbs - s_afFilterInputThresholds[i - 1])
                    / (s_afFilterInputThresholds[i] - s_afFilterInputThresholds[i - 1]);
                return (pValues[i - 1] + f * (pValues[i] - pValues[i - 1])) * fScale;
            }
            ++i;
        }
        return pValues[5] * fScale;
    }

    const Fun_Runtime::cClass &cPlayer::RetClass() const
    {
        return *ms_pcPlayerClass;
    }

    bool cPlayer::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPlayerClass->IsA(c);
    }

    Fun_Runtime::cClass &cPlayer::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cPlayerClass = new Fun_Runtime::cClass(4, "cPlayer", 0x1160);
        return *cPlayerClass;
    }

    RWS::CAttributeHandler *cPlayer::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cPlayerPrototype(packet);
    }

    Fun_Runtime::RetVal cPlayer::cPlayerPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    RWS::CAttributeHandler *cPlayer::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cPlayer;
        return 0;
    }

    const char *cPlayer::RetName() const
    {
        return m_strName;
    }

    const char *cPlayer::RetClassName() const
    {
        return "cPlayer";
    }

    void cBreakoutInputScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nMovement");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nEnterVehicle");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nObjectInteract");
        lua_pushnumber(state, 4.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nNone");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nAll");
        lua_pushnumber(state, 7.0f);
        lua_settable(state, -3);
    }

    // CD2 0x82723828: the pickup gate. The player must allow it, its character must be off the ground, the
    // controller must not be near the ground, and the character's strength level must reach the threshold.
    // Descriptive name is ours; the fields and helpers it uses are already modelled.
    bool cPlayer::IsAllowedToPickUpObject()
    {
        if (m_byteDA2 && !RetCharacter()->IsOnGround() && !RetCharacter()->m_pPhantom->IsNearGround())
        {
            CHARACTER::cCharacter *pCharacter = RetCharacter();
            unsigned char nRequiredStrength = g_nRequiredStrengthToPickUp;
            if (pCharacter->RetStrengthLevel() >= nRequiredStrength)
                return true;
        }
        return false;
    }

    // CD2 0x827238F8: the targeting interface's focus point. CD2 re-derives the character and its targeting object
    // for every call, so the source repeats RetCharacter() rather than caching the pointer.
    Fun_Runtime::Vec3 cPlayer::RetTargetFocusPoint()
    {
        if (RetCharacter()->RetTargeting()->vf38())
        {
            if (RetCharacter()->RetTargeting()->vf39())
            {
                unsigned char nSubTarget = RetCharacter()->RetTargeting()->vf29();
                return RetCharacter()->RetTargeting()->vf7(nSubTarget);
            }
            return Fun_Runtime::Vec3(m_vTargetFocus);
        }
        return RetCharacter()->RetTargeting()->vf8();
    }

    // CD2 0x82723C80: cPlayer's slot-124 override copies a script host's position into the caller's vector.
    bool cPlayer::vf124(Fun_Runtime::cScriptHost *pObj, Fun_Runtime::Vec3 *pOut)
    {
        *pOut = pObj->RetScriptPosition();
        return true;
    }

    // CD2 0x82723CD0: recompute m_nCameraMode from the active camera; when that camera is not in the fixed mode,
    // look through the camera manager's list for a fixed camera in mode 0x15. Field names follow cVirtualCamera.h.
    void cPlayer::UpdateCameraMode()
    {
        if (!m_pCamera)
            return;
        int nNewMode = m_nCameraMode;
        if (m_pCamera->RetCameraState() == 3)
        {
            nNewMode = m_pCamera->RetCameraMode();
        }
        else
        {
            Fun_Runtime::cPointerList<void *> &cameras = Cam::cCameraManager::RetInstanceInline()->RetCameras();
            for (Fun_Runtime::cListNode *pNode = cameras.begin(); pNode != cameras.end(); pNode = pNode->m_pNext)
            {
                unknown::cVirtualCamera *pCamera = static_cast<unknown::cVirtualCamera *>(pNode->m_pValue);
                if (pCamera->RetCameraMode() == 0x15)
                {
                    if (pCamera->RetCameraState() == 3)
                        nNewMode = 0x15;
                    break;
                }
            }
        }
        if (m_nCameraMode != nNewMode)
            m_nCameraMode = nNewMode;
    }

    // CD2 0x82723D50: primary slot 22 forwards the frame update to MainUpdate.
    void cPlayer::PreTickUpdate(float fDeltaTime)
    {
        MainUpdate();
    }

    // CD2 0x82723E80 (primary slot 23): the inherited tick, then the local player's skill-pickup manager. The
    // 10-iteration empty loop is CD2's own spin; the pickup-manager gate re-reads g_pLocalPlayer after the calls
    // because those calls may change it.
    void cPlayer::TickUpdate(float fDeltaTime)
    {
        Ext_82360580(this, fDeltaTime);
        if (g_pLocalPlayer != this)
            return;
        ORB::cSkillPickupManager &manager = m_SkillPickupManager;
        if (g_83097AE6)
        {
            Ext_82756918(&manager, fDeltaTime);
            Ext_82203190(&manager, fDeltaTime);
            if (manager.m_pPlayer == g_pLocalPlayer)
                Ext_82756590(&manager);
        }
        Ext_82760628();
        Ext_8275B990();
        if (this == g_pLocalPlayer)
        {
            Ext_82767258();
            for (unsigned char i = 0; i < 10; ++i)
                ;
        }
    }

    // CD2 0x827240B8 (slot 69): the base observer update, then the AI entity's slot-5 update, then the character's
    // bit 0x80.
    void cPlayer::vf69()
    {
        CHARACTER::cCharacterInterface::vf69();
        m_pAIEntity->vf5();
        RetCharacter()->m_flags2815 |= 0x80;
    }

    // CD2 0x82724448: the character is in a vehicle (its state-info bit 0x40) while the vehicle pointer is live, so
    // the camera takes the vehicle's transform. Otherwise a ragdolling character (or one that wants to) reports the
    // character transform, and a standing one reports its head transform. RuffKing's name; field names from there.
    void cPlayer::GetBodyMatrix(Fun_Runtime::Mtx *pMatrix)
    {
        CHARACTER::cCharacter *pCharacter = RetCharacter();
        CHARACTER::cActionManagerCharacterStateInfo &state =
            pCharacter->RetActionManager().RetCharacterStateInfo();
        if (state.m_flags[1] & 0x40)
        {
            *pMatrix = state.RetVehicle()->RetTransform();
        }
        else if (pCharacter->IsUsingRagdoll() || pCharacter->m_bWouldLikeRagdoll)
        {
            *pMatrix = pCharacter->RetTransform();
        }
        else
        {
            *pMatrix = pCharacter->m_HeadTransform;
        }
    }

    // CD2 0x82721A98: the player's event-handler override. It ignores the script manager's begin/end-play
    // notifications and re-reads the active camera's mode when a virtual-camera-mode change is posted.
    void cPlayer::HandleEvents(RWS::CMsg &msg)
    {
        if (msg.Id == unknown::iMsgScriptManagerBeginPlay)
            return;
        if (msg.Id == unknown::iMsgScriptManagerEndPlay)
            return;
        if (msg.Id != iMsgVirtualCameraModeChanged)
            return;
        UpdateCameraMode();
    }

    void cPlayer::SetAIActive(bool active)
    {
        m_bIsAIActive = active;
        SetAITargeting(m_bIsAITargeting);
    }

    bool cPlayer::IsAIActive() const
    {
        return m_bIsAIActive;
    }

    bool cPlayer::IsAITargeting() const
    {
        return m_bIsAITargeting;
    }

    void cPlayer::SetAutomaticAIBreakout(bool enabled, int flags)
    {
        m_bAutomaticAIBreakout = enabled;
        m_nAutomaticAIBreakoutFlags = flags;
    }

    bool cPlayer::IsAutomaticAIBreakout() const
    {
        return m_bAutomaticAIBreakout;
    }

    int cPlayer::RetAutomaticAIBreakoutFlags() const
    {
        return m_nAutomaticAIBreakoutFlags;
    }

    unknown::cVirtualCamera *cPlayer::RetCameraPtr() const
    {
        return m_pCamera;
    }

    // CD2 0x82724928: only the local player can be playing a mini-game, and only when the current session was
    // started as one. RuffKing's names.
    bool cPlayer::IsPlayingAMiniGame() const
    {
        if (this == g_pLocalPlayer)
        {
            GameManagement::cGameModeSession *pSession = GameManagement::RetGameModeManager()->RetCurrentGameModeSession();
            if (pSession)
            {
                if (pSession->m_eSessionStartMethod == GameManagement::eGMSM_MiniGame)
                    return true;
            }
        }
        return false;
    }

    void cPlayer::PostTickUpdate(float fDeltaTime)
    {
        if (m_bGatheredObjectsValid)
        {
            m_vGatheredObjects.clear();
            m_bGatheredObjectsValid = true;
        }
    }

    cNonGameBase *cPlayer::RetGatheredNearestObject(float fIndex)
    {
        cNonGameBase *pGathered;
        if (!m_bGatheredObjectsValid)
            pGathered = 0;
        else if (fIndex < 1.0f)
            pGathered = 0;
        else if (!(fIndex > (float)(m_vGatheredObjects.size() + 1)))
            pGathered = m_vGatheredObjects[(int)fIndex - 1];
        else
            pGathered = 0;
        return pGathered;
    }

    void cPlayer::SetAITargeting(bool bAITargeting)
    {
        if (m_bIsAIActive || !bAITargeting)
        {
            CHARACTER::cCharacter *pCharacter = RetCharacter();
            if (pCharacter && pCharacter->IsA(*CHARACTER::cCwTransCharacterWrapper::ms_pcCwTransCharacterWrapperClass))
                static_cast<CHARACTER::cCwTransCharacterWrapper *>(pCharacter)->SetAITargeting(bAITargeting);
        }
        m_bIsAITargeting = bAITargeting;
    }

    void cPlayer::ForceCharacterH2HContact()
    {
        m_nH2HContactFrame = GMan::cGameManager::ms_nGameTicks;
    }

    bool cPlayer::HasRecentlyHadH2HContact()
    {
        return GMan::cGameManager::ms_nGameTicks < m_nH2HContactFrame + 30;
    }



    bool cPlayer::vf97()
    {
        return m_byteD99;
    }

    // CD2 0x827209E0: authority-only state update. Once the character position is cached, the change in height
    // selects an action state (0xD climbing, 0xC falling, 0xB when the fall threshold is exceeded). Names are ours.
    void cPlayer::vf128()
    {
        if (!IsAuthority())
            return;
        if (m_cachedPositionState.valid)
            return;
        // The reference makes the compiler base both stores on this+0x560, as CD2 does.
        cCachedPositionState &state = m_cachedPositionState;
        state.position = RetCharacter()->RetScriptPosition();
        state.valid = true;
        float fDelta = m_cachedPositionState.position.y - m_cachedPositionState.height;
        if (fDelta > 10.0f)
            AI_ApplyPlayerActionState(0xD);
        else if (fDelta < -20.0f)
            AI_ApplyPlayerActionState(0xC);
        else if (m_cachedPositionState.threshold > 10.0f)
            AI_ApplyPlayerActionState(0xB);
    }

    void cPlayer::vf130()
    {
        m_fEC4 = 0.0f;
    }

    // CD2 0x82720AD0: the AI fire/throw agents call it before acting on this player. RuffKing's name.
    bool cPlayer::IsPlayerRecentlyStunnedOrDamagedNotControllable()
    {
        if (m_fEC4 < m_fEC0)
            return true;
        if (RetCharacter()->RetActionManager().m_nFlags5E6 & 0x10)
            return true;
        if (RetCharacter()->RetActionManager().m_nFlags5E6 & 0x20)
            return true;
        if (!(RetCharacter()->RetActionManager().m_nFlags5E8 & 0x1)
            && (RetCharacter()->RetActionManager().m_nFlags5E5 & 0x2))
            return true;
        return false;
    }

    void cPlayer::vf131()
    {
        if (m_eNetRole == eNR_Authority)
        {
            Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
            if (pController)
                pController->DebounceAction(GA_CHARACTER_OBJECTDROP);
        }
    }

    // CD2 0x82720CF0: a failed pickup notifies the trigger manager for the local player, then (as authority)
    // debounces the object-drop action, as vf131 does.
    void cPlayer::vf133()
    {
        if (this == g_pLocalPlayer)
            Trigger::cTriggerManager::Instance().NotifyEvent(Trigger::eTriggerEvent_FailedPickUpObject);
        if (m_eNetRole == eNR_Authority)
        {
            Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
            if (pController)
                pController->DebounceAction(GA_CHARACTER_OBJECTDROP);
        }
    }

    void cPlayer::vf134()
    {
        if (m_eNetRole == eNR_Authority)
        {
            Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
            if (pController)
                pController->DebounceAction(GA_CHARACTER_OBJECTINTERACT);
        }
    }

    bool cPlayer::ShouldTriggerFootStepEvent()
    {
        return RetCharacter()->RetLODLevel() <= 1;
    }

    bool cPlayer::ShouldTriggerBulletSoundEvent()
    {
        float fTime = AI::RetGameTime();
        if (m_fLastBulletSoundTime < fTime - 1.0f)
        {
            m_fLastBulletSoundTime = fTime;
            return true;
        }
        return false;
    }

    // CD2 0x827257B8: only the local player can activate a camera cut, and only while a cut is permitted and the
    // player is within the squared radius of the cached cut position. RuffKing names the fields.
    bool cPlayer::IsAllowedToActivateCameraCut()
    {
        if (this != g_pLocalPlayer)
            return false;
        if (!m_bCanCameraCut && !m_bForceCameraCut)
            return false;
        __vector4 vDiff = __vsubfp(m_vCameraCutPos.v, RetScriptPosition().v);
        float fDistSq = __vmsum3fp(vDiff, vDiff).x;
        if (fDistSq < m_fCameraCutRadSq)
            return true;
        return false;
    }

    // CD2 0x82725AA8 (RuffKing's name): a forced cut is always active; otherwise the active camera reports it.
    bool cPlayer::IsCameraCutActive()
    {
        unknown::cVirtualCamera *pCamera = unknown::RetActiveCamera();
        if (!pCamera)
            return false;
        return m_bForceCameraCut || pCamera->RetCameraMode() == 0xC;
    }

    // CD2 0x82725B18 (RuffKing's name): authority only; the camera-cut input activates the default action
    // unless a cut is already permitted, and the vehicle-entry input always does.
    bool cPlayer::ShouldDoDefaultActionOverCameraCut()
    {
        Input::cGameController *pController = GetGameController();
        if (!pController)
            return false;
        return (pController->CanActivateAction(GA_CHARACTER_ACTIVATECAMCUT) && !m_bCanCameraCut)
            || pController->CanActivateAction(GA_CHARACTER_ENTERVEHICLE);
    }

    // CD2 0x82725BE0 (RuffKing's name): debounce the camera-cut action when it just activated a cut, or when the
    // vehicle-entry action is active.
    void cPlayer::DebounceDefaultActionOverCameraCut()
    {
        if (m_eNetRole != eNR_Authority)
            return;
        Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
        if (!pController)
            return;
        if (pController->CanActivateAction(GA_CHARACTER_ACTIVATECAMCUT) && !m_bCanCameraCut)
            pController->DebounceAction(GA_CHARACTER_ACTIVATECAMCUT);
        else if (pController->CanActivateAction(GA_CHARACTER_ENTERVEHICLE))
            pController->DebounceAction(GA_CHARACTER_ACTIVATECAMCUT);
    }

    // CD2 0x82725858: clear the forced cut, debounce the activate-cut action as authority, then re-try a cut.
    void cPlayer::UpdateCameraCut()
    {
        m_bForceCameraCut = false;
        if (m_eNetRole == eNR_Authority)
        {
            Input::cGameController *pController = Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
            if (pController)
                pController->DebounceAction(GA_CHARACTER_ACTIVATECAMCUT);
        }
        TryActivateCameraCut();
    }

    static RWS::CClassFactory::CRegistrar cPlayerRegistrar(
        "cPlayer", cPlayer::MakeNew, 0x1160, false);

    // CD2 0x82FF3CC8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cPlayercCharacterEntityIFInheritRegistrar(
        PLAYER::cPlayer::StaticCreateClass(), AI::cCharacterEntityIF::StaticCreateClass());

    // CD2 0x82FF3C60: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cPlayercDebugPageHandlerInheritRegistrar(
        PLAYER::cPlayer::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());

    // CD2 0x82FF3D80: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cPlayerSpawningRegistrar(
        cPlayer::StaticCreateClass(), cPlayer::SpawnFromPrototype);

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cPlayer> cPlayerScriptRegistrar(
        "cPlayer", "cCharacterEntityIF");

    const Fun_Runtime::cScriptTypeRegistration *cPlayer::RetScriptTypeRegistration() const
    {
        return &cPlayerScriptRegistrar;
    }
    // CD2 0x82FF3E20 registers enum object 0x8384A848 with table 0x8213D54C.
    static cBreakoutInputScriptRegistration g_cBreakoutInputScriptRegistration;

}
