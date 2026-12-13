// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GameRenderer/cScreenCapture.h"
#include "fun_runtime/class.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"

namespace GameRenderer
{
    bool g_bCaptureForceFX = true;

    cScreenCapture *g_pScreenCapture = 0;

    const char *cScreenCapture::RetClassName() const
    {
        return "cScreenCapture";
    }

    void cScreenCapture::PropagateAttributes()
    {
        m_bCaptureActive = false;
    }

    static RWS::CClassFactory::CRegistrar cScreenCaptureRegistrar(
        "cScreenCapture", cScreenCapture::MakeNew, 0x1F0, false);

    // CD2 0x826657A0: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cScreenCapture::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cScreenCapture;
    }

    // CD2 0x82666D08: "screencapture", takes a screenshot this frame.
    void TakeScreenshot(void *, wchar_t *)
    {
        if (g_pScreenCapture)
            g_pScreenCapture->m_bCaptureRequested = true;
    }

    // CD2 0x82666D28: "screenupload", requests a capture and upload this frame.
    void UploadScreenshot(void *, wchar_t *)
    {
        cScreenCapture *pCapture = g_pScreenCapture;
        if (pCapture)
        {
            pCapture->m_bUploadRequested = true;
            pCapture->m_bCaptureRequested = true;
        }
    }

    // CD2 0x82666E78: "stopmc", stops the current movie capture.
    void StopMovieCapture(void *, wchar_t *)
    {
        if (g_pScreenCapture)
            g_pScreenCapture->m_fCaptureTime = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
    }

    // CD2 0x82666ED0: "resetfc", resets the frame counter for output.
    void ResetFrameCounter(void *, wchar_t *)
    {
        if (g_pScreenCapture)
            g_pScreenCapture->m_nFrameCounter = 0;
    }

    // CD2 0x82666FD8: "capdefaultfx", use the in-game effect settings for capture.
    void SetCaptureDefaultFX(void *, wchar_t *)
    {
        g_bCaptureForceFX = false;
    }

    // CD2 0x82666FE8: "capforcefx", force the special effects on for capture.
    void SetCaptureForceFX(void *, wchar_t *)
    {
        g_bCaptureForceFX = true;
    }
}
