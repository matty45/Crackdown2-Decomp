#ifndef GameRenderer_cScreenCapture_H
#define GameRenderer_cScreenCapture_H

#include "cd2/layout.h"
#include "rws/attributes.h"

namespace GameRenderer
{
    // CD2 0x8309C02E: the "capforcefx" console command sets it to 1 and "capdefaultfx" clears it.
    // Name ours; the CD2 constructor registers those two commands against these setters.
    extern bool g_bCaptureForceFX;

    class cScreenCapture;

    // CD2 0x83800D0C: the singleton the constructor stores itself into; the screenshot console commands use it.
    extern cScreenCapture *g_pScreenCapture;

    class cScreenCapture : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x82666B40 (primary slot 2): clears the flag at 0x1CC.
        virtual void PropagateAttributes();
    public:
        // Out of line: CD2 0x826661F0 (MakeNew calls it).
        cScreenCapture();

    public:
        unsigned char m_unmodelled18[0x30 - 0x18];
        float m_fCaptureTime;                  // 0x30, movie-capture length (start/stopmc)
        unsigned char m_unmodelled34[0x3C - 0x34];
        bool m_bCaptureRequested;              // 0x3C, screencapture/startmc
        bool m_bMovieCaptureRequested;         // 0x3D, startmc
        unsigned char m_unmodelled3E[0x40 - 0x3E];
        int m_nFrameCounter;                   // 0x40, resetfc
        unsigned char m_unmodelled44[0x1CC - 0x44];
        // Name ours: PropagateAttributes (0x82666B40) clears this byte; nothing else in the file writes it.
        bool m_bCaptureActive;                 // 0x1CC
        unsigned char m_unmodelled1CD[0x1E8 - 0x1CD];
        bool m_bUploadRequested;               // 0x1E8, screenupload
        unsigned char m_unmodelled1E9[0x1F0 - 0x1E9];

        CD2_LAYOUT_CHECKS(cScreenCapture, CD2_SIZE(cScreenCapture, 0x1F0)
            CD2_OFFSET(cScreenCapture, m_fCaptureTime, 0x30)
            CD2_OFFSET(cScreenCapture, m_bCaptureRequested, 0x3C)
            CD2_OFFSET(cScreenCapture, m_bMovieCaptureRequested, 0x3D)
            CD2_OFFSET(cScreenCapture, m_nFrameCounter, 0x40)
            CD2_OFFSET(cScreenCapture, m_bCaptureActive, 0x1CC)
            CD2_OFFSET(cScreenCapture, m_bUploadRequested, 0x1E8))

    };
}

#endif
