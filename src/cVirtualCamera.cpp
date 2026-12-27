// src/cVirtualCamera.cpp
//
// Class: cVirtualCamera (namespace: unknown). The class is not in RuffKing; its layout comes from CD2's code alone.
// The address range and the evidence for it are in config/splits.txt. The open functions:
//     py -I tools/cd2.py tasks src/cVirtualCamera.cpp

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
#include "gom/game_base.h"
#include "rws/classfactory.h"
#include "unknown/cVirtualCamera.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "GDb/console.h"
#include "AI/cCameraAnimationEvent.h"
#include "AI/cAIEventManager.h"
#include "Cam/cCameraManager.h"
#include "GameManagement/cGameModeManager.h"
#include "GameManagement/cGameModeSession.h"
#include "PLAYER/cPlayer.h"
#include "fun_runtime/pointer_list.h"
#include "fun_runtime/randgen.h"
#include "fun_runtime/maths.h"
#include "RPG/cSkillSet.h"
#include <math.h>
#include <stdio.h>
#include <new>

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cCameraAnimationEvent::RetScriptTypeRegistration() const
    {
        return &g_cCameraAnimationEvent;
    }
}

namespace unknown
{
    const Fun_Runtime::cClass &cVirtualCamera::RetClass() const
    {
        return *ms_pcVirtualCameraClass;
    }

    bool cVirtualCamera::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcVirtualCameraClass->IsA(c);
    }

    RWS::CAttributeHandler *cVirtualCamera::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cVirtualCamera;
    }

    const Fun_Runtime::cClass *cVirtualCamera::ms_pcVirtualCameraClass = &cVirtualCamera::StaticCreateClass();

    Fun_Runtime::cClass &cVirtualCamera::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cVirtualCameraClass = new Fun_Runtime::cClass(0x637, "cVirtualCamera", 0xF10);
        return *cVirtualCameraClass;
    }
}

namespace Fun_Runtime
{
    template <>
    void cScriptTypeRegistrar<unknown::cVirtualCamera>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("WarpToLookAt", &unknown::cVirtualCamera::WarpToLookAt));
    }
}

namespace unknown
{

    static RWS::CClassFactory::CRegistrar cVirtualCameraRegistrar(
        "cVirtualCamera", cVirtualCamera::MakeNew, 0xF10, false);

    // CD2 0x82FAB6A8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cVirtualCameracGameBaseInheritRegistrar(
        unknown::cVirtualCamera::StaticCreateClass(), cGameBase::StaticCreateClass());

    // CD2 0x82FAB710: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cVirtualCameracDebugPageHandlerInheritRegistrar(
        unknown::cVirtualCamera::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());

    const char *cVirtualCamera::RetClassName() const
    {
        return "cVirtualCamera";
    }

    // CD2 script-type registration; constructor/table evidence identifies the child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cVirtualCamera> cVirtualCameraScriptRegistrar(
        "cVirtualCamera", "cGameBase");

    const Fun_Runtime::cScriptTypeRegistration *cVirtualCamera::RetScriptTypeRegistration() const
    {
        return &cVirtualCameraScriptRegistrar;
    }

    // CD2 0x8252D5A8: primary slot 141. Name ours.
    void cVirtualCamera::vf141()
    {
        m_byte124 = 0;
        m_word7C4 = 2;
    }

    // CD2 0x8252DB88: changes the camera mode. Mode 0x18 first detaches the debug-camera body unless a
    // mini-game session owns the camera, then the base mode change runs and the mode-derived flags are reset.
    void cVirtualCamera::ChangeMode(eCameraMode mode)
    {
        if (mode == static_cast<eCameraMode>(0x18))
        {
            GameManagement::cGameModeSession *session =
                GameManagement::RetGameModeManager()->RetCurrentGameModeSession();
            if (session && session->m_eGameModeStatus == GameManagement::eGMMS_PostGame)
                return;
            m_BodyPointer = 0;
            m_f340 = 0.0f;
        }
        Ext_823632D0(this, mode);
        const int current = m_word7BC;
        if (current == 0 || current == 1 || current == 4 || current == 5 || current == 6
            || current == 7 || current == 12 || current == 8 || current == 9 || current == 10
            || current == 11)
            m_byte4E6 = 0;
        if (current == 13 || current == 14)
            m_byte4E6 = 1;
        if (current != 10)
            m_byte4E5 = 0;
    }

    // CD2 0x8252E088: converts the direction from `from` to `to` to pitch and yaw in degrees.
    // The function and parameter names are ours (the class is not in either reference build).
    void CalcDirectionAngles(const Fun_Runtime::Vec3 &from, const Fun_Runtime::Vec3 &to, float *pitch, float *yaw)
    {
        __vector4 delta = __vsubfp(from.v, to.v);
        *yaw = static_cast<float>(atan2(static_cast<double>(delta.x), static_cast<double>(delta.z)));
        *pitch = static_cast<float>(atan2(static_cast<double>(delta.y),
            static_cast<double>(sqrtf(delta.x * delta.x + delta.z * delta.z))));
        *yaw = XMConvertToDegrees(*yaw);
        *yaw = static_cast<float>(fmod(static_cast<double>(*yaw), 360.0));
        *pitch = XMConvertToDegrees(*pitch);
        *pitch = static_cast<float>(fmod(static_cast<double>(*pitch), 360.0));
    }

    // CD2 0x8252E160: the pitch and yaw in degrees of the direction a matrix faces. The names are ours.
    void CalcMatrixAngles(const Fun_Runtime::Mtx &matrix, float *pitch, float *yaw)
    {
        Fun_Runtime::Vec3 direction;
        direction.Set(0.0f, 0.0f, 1.0f);
        Fun_Runtime::TransVector(direction, matrix);
        const float fDistance = sqrtf(direction.x * direction.x + direction.z * direction.z);
        *yaw = XMConvertToDegrees(
            static_cast<float>(atan2(static_cast<double>(direction.x), static_cast<double>(direction.z))));
        *yaw = static_cast<float>(fmod(static_cast<double>(*yaw), 180.0));
        *pitch = XMConvertToDegrees(
            static_cast<float>(atan2(static_cast<double>(direction.y), static_cast<double>(fDistance))));
        *pitch = static_cast<float>(fmod(static_cast<double>(*pitch), 180.0));
    }

    // CD2 0x8252E910: applies the stored camera mode, then flags the local player's camera state. Name ours.
    void cVirtualCamera::ApplyCameraMode()
    {
        ChangeMode(static_cast<eCameraMode>(m_word9D0));
        PLAYER::cPlayer *player = PLAYER::cPlayer::g_pLocalPlayer;
        if (player)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(player->RetCamera());
            const bool ok = player->RetCamera() && camera->m_word7BC == 0x15 && camera->m_word7B4;
            if (!ok)
                player->SetCameraModeDirty();
        }
    }

    // CD2 0x825304D8: reads the followed player's fighting skill through the character's skill set.
    // The function name is ours; the slot and the skill are evidenced by the clamp and the array offset.
    char cVirtualCamera::RetTargetFightingSkillIndex() const
    {
        char index = 0;
        if (m_pTarget370)
        {
            if (m_pTarget370->RetCharacter()->RetSkillSet())
            {
                signed char level = m_pTarget370->RetCharacter()->RetSkillSet()->RetActualSkill(RPG::eSk_Fighting);
                index = Fun_Runtime::Clamp<signed char>(level, 1, 5) - 1;
            }
        }
        return index;
    }

    void cVirtualCamera::ToggleByte4E5()
    {
        m_byte4E5 = !m_byte4E5;
    }

    void AutoCamera(void *object, wchar_t *)
    {
        static_cast<cVirtualCamera *>(object)->ChangeMode(cVirtualCamera::eAutomatic);
    }

    void FixedCamera(void *object, wchar_t *)
    {
        static_cast<cVirtualCamera *>(object)->ChangeMode(cVirtualCamera::eFixed);
    }

    void FixedTrackingCamera(void *object, wchar_t *)
    {
        static_cast<cVirtualCamera *>(object)->ChangeMode(cVirtualCamera::eFixedTracking);
    }

    void SatelliteCamera(void *object, wchar_t *)
    {
        static_cast<cVirtualCamera *>(object)->ChangeMode(cVirtualCamera::eSatellite);
    }

    // CD2 0x825342D0: console handler that switches the active camera to mode 15. Name ours.
    void SetCameraMode15(void *, wchar_t *)
    {
        RetActiveCamera()->ChangeMode(static_cast<cVirtualCamera::eCameraMode>(0xF));
    }

    void FlyCamera(void *object, wchar_t *)
    {
        static_cast<cVirtualCamera *>(object)->ChangeMode(cVirtualCamera::eFly);
    }

    // CD2 0x82534300: console handler that toggles the debug camera activity volume and reports the new state.
    void ToggleDebugCameraVolume(void *, wchar_t *)
    {
        Cam::cCameraManager *manager = Cam::cCameraManager::RetInstanceInline();
        GameManagement::cList &cameras = manager->RetCameras();
        Fun_Runtime::cListNode *end = cameras.end();
        for (Fun_Runtime::cListNode *node = cameras.begin(); node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_word7BC == 0x15)
            {
                camera->SetDebugVolume(camera->m_byte352 == 0);
                const wchar_t *message = camera->m_byte352
                    ? L"Debug camera activity volume on"
                    : L"Debug camera activity volume off";
                GDb::ConsoleOutput(message);
                return;
            }
        }
    }

    // CD2 0x825343A8: finds the in-use camera that follows the local player. Name ours.
    void SelectLocalPlayerCamera()
    {
        Cam::cCameraManager *manager = Cam::cCameraManager::RetInstanceInline();
        GameManagement::cList &cameras = manager->RetCameras();
        Fun_Runtime::cListNode *end = cameras.end();
        cVirtualCamera *result;
        for (Fun_Runtime::cListNode *node = cameras.begin(); node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_byte350 != 0 && camera->m_pTarget370 == PLAYER::cPlayer::g_pLocalPlayer)
            {
                result = camera;
                // A break makes the not-found zero its own path; CD2 shares one `li 0` after the loop.
                goto done;
            }
        }
        result = 0;
    done:
        ActivateCamera(result);
    }

    // CD2 0x82534400: console handler that toggles the fly camera and reports the new state. Name ours.
    void ToggleFlyCamera(void *, wchar_t *)
    {
        if (ToggleFlyCameraMode())
            GDb::ConsoleOutput(L"Fly camera activated.");
        else
            GDb::ConsoleOutput(L"Fly camera deactivated.");
    }

    // CD2 0x83800A7E, whether the fly camera is on (name ours). Static: ToggleFlyCameraMode returns the value it stored
    // although a store through a pointer follows, so the compiler knew that no pointer reaches the flag.
    static bool g_bFlyCameraActive = false;
    bool g_bCameraControlActive = false;

    static inline cVirtualCamera *FindFlyCamera(Cam::cCameraManager *manager)
    {
        GameManagement::cList &cameras = manager->RetCameras();
        for (Fun_Runtime::cListNode *node = cameras.begin(); node != cameras.end(); node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->RetCameraMode() == 0x15)
                return camera;
        }
        return 0;
    }

    // CD2 0x82534458: puts the fly camera on the first player's place, or back, and returns whether it is on.
    bool ToggleFlyCameraMode()
    {
        Cam::cCameraManager *manager = Cam::cCameraManager::RetInstanceInline();
        cVirtualCamera *active = manager->Ret1stPlayerCamera();
        cVirtualCamera *fly = FindFlyCamera(manager);
        if (active && fly)
        {
            fly->m_byte124 = 0;
            if (!g_bFlyCameraActive && active->RetTargetPlayer())
            {
                Ext_82388AC0();
                SetCameraFromMatrix(fly, &active->m_Transform, false);
                g_bFlyCameraActive = true;
                PLAYER::cPlayer *followed = active->m_pTarget370;
                fly->m_pTarget370 = followed;
                if (followed)
                    followed->SetCamera(fly);
            }
            else
            {
                Cam::cCameraManager::ActivateLocalPlayerCamera();
                fly->ApplyCameraMode();
                g_bFlyCameraActive = false;
                PLAYER::cPlayer *followed = active->m_pTarget370;
                if (followed)
                    followed->SetCamera(active);
            }
        }
        return g_bFlyCameraActive;
    }

    // CD2 0x82534550: console handler that switches the fly camera onto the local player's second control.
    // The function and field names are ours (the class is not in either reference build).
    void ToggleSecondControlFlyCamera(void *, wchar_t *)
    {
        PLAYER::cPlayer *player = PLAYER::cPlayer::g_pLocalPlayer;
        if (!player)
            return;
        Cam::cCameraManager *manager = Cam::cCameraManager::RetInstanceInline();
        GameManagement::cList &cameras = manager->RetCameras();
        Fun_Runtime::cListNode *begin = cameras.begin();
        Fun_Runtime::cListNode *end = cameras.end();
        cVirtualCamera *active;
        for (Fun_Runtime::cListNode *node = begin; node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_byte350 != 0 && camera->m_pTarget370 == player)
            {
                active = camera;
                goto foundActive;
            }
        }
        active = 0;
    foundActive:
        cVirtualCamera *fly;
        for (Fun_Runtime::cListNode *node = begin; node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_word7BC == 0x15)
            {
                fly = camera;
                goto foundBoth;
            }
        }
        fly = 0;
    foundBoth:
        if (!active || !fly)
            return;
        if (!g_bFlyCameraActive)
        {
            Ext_82388AC0();
            SetCameraFromMatrix(fly, &active->m_Transform, true);
            g_bFlyCameraActive = true;
            PLAYER::cPlayer *followed = active->m_pTarget370;
            fly->m_pTarget370 = followed;
            if (followed)
                followed->SetCamera(fly);
            GDb::ConsoleOutput(L"Fly camera on second control activated.");
            g_bCameraControlActive = true;
        }
        else
        {
            Cam::cCameraManager::ActivateLocalPlayerCamera();
            fly->ApplyCameraMode();
            g_bFlyCameraActive = false;
            PLAYER::cPlayer *followed = active->m_pTarget370;
            if (followed)
                followed->SetCamera(active);
            g_bCameraControlActive = false;
            GDb::ConsoleOutput(L"Fly camera on second control deactivated.");
        }
    }

    // CD2 0x82534698: companion handler that also clears both cameras' debug volumes.
    void SetSecondControlFlyCamera(void *, wchar_t *)
    {
        PLAYER::cPlayer *player = PLAYER::cPlayer::g_pLocalPlayer;
        if (!player)
            return;
        Cam::cCameraManager *manager = Cam::cCameraManager::RetInstanceInline();
        GameManagement::cList &cameras = manager->RetCameras();
        Fun_Runtime::cListNode *begin = cameras.begin();
        Fun_Runtime::cListNode *end = cameras.end();
        cVirtualCamera *active;
        for (Fun_Runtime::cListNode *node = begin; node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_byte350 != 0 && camera->m_pTarget370 == player)
            {
                active = camera;
                goto tentActive;
            }
        }
        active = 0;
    tentActive:
        cVirtualCamera *fly;
        for (Fun_Runtime::cListNode *node = begin; node != end; node = node->m_pNext)
        {
            cVirtualCamera *camera = static_cast<cVirtualCamera *>(node->m_pValue);
            if (camera->m_word7BC == 0x15)
            {
                fly = camera;
                goto tentBoth;
            }
        }
        fly = 0;
    tentBoth:
        if (!active || !fly)
            return;
        if (!g_bFlyCameraActive)
        {
            Ext_82388AC0();
            fly->SetDebugVolume(false);
            active->SetDebugVolume(true);
            SetCameraFromMatrix(fly, &active->m_Transform, true);
            g_bFlyCameraActive = true;
            PLAYER::cPlayer *followed = active->m_pTarget370;
            fly->m_pTarget370 = followed;
            if (followed)
                followed->SetCamera(fly);
            GDb::ConsoleOutput(L"Fly camera on second control activated.");
            g_bCameraControlActive = true;
        }
        else
        {
            Cam::cCameraManager::ActivateLocalPlayerCamera();
            fly->ApplyCameraMode();
            g_bFlyCameraActive = false;
            PLAYER::cPlayer *followed = active->m_pTarget370;
            if (followed)
                followed->SetCamera(active);
            g_bCameraControlActive = false;
            GDb::ConsoleOutput(L"Fly camera on second control deactivated.");
        }
    }

    bool g_bCameraSmoothing = true;

    void ToggleCameraSmoothing(void *, wchar_t *)
    {
        g_bCameraSmoothing = !g_bCameraSmoothing;
        if (g_bCameraSmoothing)
            GDb::ConsoleOutput(L"Camera Smoothing ON");
        else
            GDb::ConsoleOutput(L"Camera Smoothing OFF");
    }

    bool g_bH2HCameraEnabled = true;

    // CD2 0x82534858: toggles the active camera's flag byte. The function and field names are ours.
    void ToggleCameraFlag()
    {
        RetActiveCamera()->ToggleFlag();
    }

    void ToggleH2HCamera(void *, wchar_t *)
    {
        g_bH2HCameraEnabled = !g_bH2HCameraEnabled;
    }

    // CD2 0x825348A0: reads five floats from the command line and stores them on the active camera.
    // The function and field names are ours.
    void SetCameraParams(void *, wchar_t *cmdLine)
    {
        // CD2 fills the five stack slots last-first (the first parsed value lands in the highest
        // slot) and reads them all out before storing the fields, so keep the reversed argument
        // order and the p0..p4 copies: they reproduce 0x825348A0's slot and load/store schedule.
        float params[5];
        swscanf(cmdLine, L"%f %f %f %f %f", &params[4], &params[3], &params[2], &params[1], &params[0]);
        cVirtualCamera *camera = RetActiveCamera();
        float p0 = params[0];
        float p1 = params[1];
        float p2 = params[2];
        float p3 = params[3];
        float p4 = params[4];
        camera->m_word870 = 0;
        camera->m_f828 = p4;
        camera->m_f82C = p3;
        camera->m_f830 = p2;
        camera->m_f834 = p1;
        camera->m_f838 = p0;
        if (camera->m_f83C == 0.0f)
            camera->InitCameraBasis();
    }

    // CD2 0x82536AD0: looks the "BoxSpin_anim.anm" entry up in the camera's animation map.
    // The function and field names are ours (the class is not in either reference build).
    void *cVirtualCamera::RetBoxSpinAnimation() const
    {
        Fun_Runtime::cMap<Fun_Runtime::cString, void *>::const_iterator it =
            m_BoxSpinAnimations.find("BoxSpin_anim.anm");
        return it->second;
    }

    // CD2 0x82536C50: leaves the debug volume, applies the stored mode and posts a camera animation
    // event when the AI event queue has room. The function name is ours.
    void cVirtualCamera::PostCameraAnimationEvent()
    {
        SetDebugVolume(false);
        ChangeMode(static_cast<eCameraMode>(m_word784));
        AI::cAIEventManager *manager = AI::cAIEventManager::ms_pEventManager;
        if (manager->RetNumEvents() < 0x5DC)
        {
            AI::cCameraAnimationEvent *pEvent =
                static_cast<AI::cCameraAnimationEvent *>(manager->AllocEventBlock(0x44));
            if (pEvent)
                new (pEvent) AI::cCameraAnimationEvent(static_cast<Fun_Runtime::cScriptHost *>(this));
            manager->AddEvent(pEvent);
        }
    }

    // CD2 0x825370B8: bounding-sphere versus the six frustum planes at 0x130.
    // Returns 2 when the sphere is inside every plane, 1 when it crosses one and 0 when it is outside.
    // The function and type names are ours (the class is not in either reference build).
    int cVirtualCamera::TestFrustum(const cCameraSphere &sphere) const
    {
        Fun_Runtime::Vec3 center(sphere.m_vCenter);
        int result = 2;
        const cCameraPlane *plane = m_aFrustumPlanes;
        for (int i = 6; i != 0; --i, ++plane)
        {
            Fun_Runtime::Vec3 normal(plane->m_vNormal);
            __vector4 dot = __vmsum3fp(center.v, normal.v);
            const float distance = dot.x - plane->m_fDistance;
            if (distance > sphere.m_fRadius)
                return 0;
            if (distance > -sphere.m_fRadius)
                result = 1;
        }
        return result;
    }

    // CD2 0x82537168: distance-scale blend. Field names are ours (the class is not in either reference build).
    void cVirtualCamera::UpdateDistanceScale(float amount, float distance)
    {
        float range;
        if (m_word7BC == 0x11)
            range = m_f8A4;
        else
            range = m_f880;
        if (distance < 0.0f)
        {
            m_f824 = amount;
            return;
        }
        if (distance >= range * range)
            return;
        const float root = sqrtf(distance);
        m_f824 = root < m_f890
            ? m_f888 * amount
            : (m_f888 - (root - m_f890) / (range - m_f890) * (m_f888 - m_f88C)) * amount;
    }

    // CD2 0x825371F0: copies one camera vector and draws three random shake offsets. Name ours.
    void cVirtualCamera::InitCameraBasis()
    {
        static Fun_Runtime::cRandGen rand;
        m_v850 = m_v840;
        m_f860 = rand.FRandx() * m_f82C;
        m_f864 = rand.FRandx() * m_f830;
        m_f868 = rand.FRandx() * m_f834;
    }

    // CD2 0x82537360: the screen position of a point in the world. A point in the camera's plane goes to the middle.
    void cVirtualCamera::ProjectPoint(Fun_Runtime::Vec2 &vScreen, const Fun_Runtime::Vec3 &vPoint) const
    {
        // The point is copied as a whole vector; Vec3's copy constructor would take its three floats.
        const Fun_Runtime::Vec3 vView = Fun_Runtime::TransPoint(vPoint.v, m_ViewMatrix);
        float fInverseDepth = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        if (fabsf(vView.z) > 0.0001f)
            fInverseDepth = 1.0f / vView.z;
        const float x = vView.x * fInverseDepth;
        const float y = vView.y * fInverseDepth;
        vScreen.x = x * g_fScreenWidth + m_f874;
        vScreen.y = y * 720.0f + m_f878;
    }
}


