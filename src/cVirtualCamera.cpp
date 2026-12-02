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
#include "GDb/console.h"
#include "AI/cCameraAnimationEvent.h"
#include "Cam/cCameraManager.h"
#include "PLAYER/cPlayer.h"
#include "fun_runtime/pointer_list.h"
#include <math.h>
#include <stdio.h>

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
        float a, b, c, d, e;
        swscanf(cmdLine, L"%f %f %f %f %f", &a, &b, &c, &d, &e);
        cVirtualCamera *camera = RetActiveCamera();
        camera->m_word870 = 0;
        camera->m_f828 = a;
        camera->m_f82C = b;
        camera->m_f830 = c;
        camera->m_f834 = d;
        camera->m_f838 = e;
        if (camera->m_f83C == 0.0f)
            camera->InitCameraBasis();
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
        if (root < m_f890)
        {
            m_f824 = m_f888 * amount;
            return;
        }
        const float t = (root - m_f890) / (range - m_f890);
        m_f824 = (m_f888 - t * (m_f888 - m_f88C)) * amount;
    }
}
