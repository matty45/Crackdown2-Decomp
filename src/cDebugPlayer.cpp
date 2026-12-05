// src/cDebugPlayer.cpp
//
// Class: cDebugPlayer (namespace: unknown). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cDebugPlayer.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/retval.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "unknown/cDebugPlayer.h"
#include "cd2/memory.h"
#include <stdio.h>
#include <stdlib.h>
#include "GDb/console.h"

namespace unknown
{
    float g_fHelicamFOV = 72.0f;

    const Fun_Runtime::cClass *cDebugPlayer::ms_pcDebugPlayerClass = &cDebugPlayer::StaticCreateClass();

    Fun_Runtime::cClass &cDebugPlayer::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cDebugPlayerClass = new Fun_Runtime::cClass(0x63D, "cDebugPlayer", 0x190);
        return *cDebugPlayerClass;
    }

    static RWS::CClassFactory::CRegistrar cDebugPlayerRegistrar(
        "cDebugPlayer", cDebugPlayer::MakeNew, 0x190, false);

    // CD2 0x82FF2CD8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cDebugPlayercNonGameBaseInheritRegistrar(
        unknown::cDebugPlayer::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    const char *cDebugPlayer::RetClassName() const
    {
        return "cDebugPlayer";
    }

    const Fun_Runtime::cClass &cDebugPlayer::RetClass() const
    {
        return *ms_pcDebugPlayerClass;
    }

    bool cDebugPlayer::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcDebugPlayerClass->IsA(c);
    }

    // CD2 0x82714730.
    cDebugPlayer::~cDebugPlayer()
    {
        Term();
    }

    RWS::CAttributeHandler *cDebugPlayer::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cDebugPlayer;
    }

    void cDebugPlayer::SetHelicamSpinRadius(void *pObjectUntyped, wchar_t *sArgs)
    {
        cDebugPlayer *pObject = static_cast<cDebugPlayer *>(pObjectUntyped);
        swscanf(sArgs, L"%f", &pObject->m_fHelicamSpinRadius);
        GDb::ConsoleOutput(L"Helicam spin radius is now %f metres.", pObject->m_fHelicamSpinRadius);
    }

    void cDebugPlayer::SetHelicamSpinSpeed(void *pObjectUntyped, wchar_t *sArgs)
    {
        cDebugPlayer *pObject = static_cast<cDebugPlayer *>(pObjectUntyped);
        swscanf(sArgs, L"%f", &pObject->m_fHelicamSpinSpeed);
        GDb::ConsoleOutput(L"Helicam spin speed is now %f degrees per second.", pObject->m_fHelicamSpinSpeed);
    }

    void cDebugPlayer::ToggleSpinningHelicam(void *pObjectUntyped, wchar_t *sArgs)
    {
        cDebugPlayer *pObject = static_cast<cDebugPlayer *>(pObjectUntyped);
        int value = 0;
        if (swscanf(sArgs, L"%d", &value) > 0)
            pObject->m_bSpinningHelicam = value != 0;
        else
            pObject->m_bSpinningHelicam = !pObject->m_bSpinningHelicam;
        GDb::ConsoleOutput(L"Spinning Helicam is %s.",
            pObject->m_bSpinningHelicam ? L"on" : L"off");
    }

    void cDebugPlayer::SetHelicamFOV(void *, wchar_t *sArgs)
    {
        float fov = static_cast<float>(_wtof(sArgs));
        if (fov > 0.0001f)
        {
            g_fHelicamFOV = fov;
            GDb::ConsoleOutput(L"HeliCam FOV set to %f degrees", fov);
        }
        else
        {
            GDb::ConsoleOutput(L"Invalid helicam FOV (usage: helifov <FOVdegrees>)");
        }
    }

    Fun_Runtime::OldVec3 cDebugPlayer::RetHelicamPosition() const
    {
        return m_HelicamPosition;
    }
}
