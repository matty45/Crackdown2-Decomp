#include "rws/attributes.h"
// unknown::cVirtualCamera: interface stand-in. CD2 constructor 0x8230C710 calls
// cGameBase and constructs cDebugPageHandler at +0x120; inheritance registrars
// identify both bases. Its descriptor and MakeNew allocation establish size 0xF10;
// unrecovered instance fields remain opaque.
// StaticCreateClass (0x8252CE88) builds cClass(0x637, "cVirtualCamera", 0xF10); 0xF10 is the size its registrar gives.
#ifndef UNKNOWN_CVIRTUALCAMERA_H
#define UNKNOWN_CVIRTUALCAMERA_H

#include "fun_runtime/class.h"
#include "gom/game_base.h"
#include "GDb/cDebugPageHandler.h"

namespace PLAYER { class cPlayer; }

namespace unknown
{
    // Names ours, from CD2's console command "toggleh2hcamera" (0x82227BD0).
    // The shared switch at 0x830A3042 is initially true and read by camera updates.
    extern bool g_bH2HCameraEnabled;
    // "togglecamerasmooth" and its ON/OFF messages identify this shared switch.
    extern bool g_bCameraSmoothing;
    void AutoCamera(void *, wchar_t *);
    void FixedCamera(void *, wchar_t *);
    void FixedTrackingCamera(void *, wchar_t *);
    void SatelliteCamera(void *, wchar_t *);
    void FlyCamera(void *, wchar_t *);
    void ToggleCameraSmoothing(void *, wchar_t *);
    void ToggleH2HCamera(void *, wchar_t *);
    // CD2 0x82534858: toggles one camera byte. Both the function and the field names are ours.
    void ToggleCameraFlag();
    // CD2 0x82534400 and 0x825342D0: console handlers. Names ours; the toggled helper (0x82534458,
    // in this file) is not written yet.
    void ToggleFlyCamera(void *, wchar_t *);
    void SetCameraMode15(void *, wchar_t *);
    bool ToggleFlyCameraMode();
    // CD2 0x825348A0: console handler that reads five floats and stores them on the active camera. Name ours.
    void SetCameraParams(void *, wchar_t *);
    // CD2 0x8220F410: hands the camera selected at CD2 0x825343A8 to its owner. Name ours.
    void ActivateCamera(class cVirtualCamera *);
    // CD2 0x825343A8: passes the camera following the local player. Name ours.
    void SelectLocalPlayerCamera();

    class cVirtualCamera : public cGameBase, public GDb::cDebugPageHandler
    {
    public:
        // Names ours, from console-command registrations and their mode arguments.
        enum eCameraMode
        {
            eAutomatic = 8, eFixed = 17, eFixedTracking = 18,
            eSatellite = 20, eFly = 22
        };
        // CD2 0x8252DB88 changes mode through 0x823632D0, then resets mode flags.
        void ChangeMode(eCameraMode);
        cVirtualCamera(); // CD2 0x8230C710, out of line
        void ToggleByte4E5();
        // CD2 0x8252CDD0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8252CDC0: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x8252CD08 / 0x8252CD18: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x8252D5A8: first virtual after cGameBase's 141 slots (primary slot 141). Name ours.
        virtual void vf141();
        // CD2 0x82537168: blends a distance output from the camera range at the given distance.
        // Descriptive name ours; the fields it touches are unrecovered (their names ours).
        void UpdateDistanceScale(float amount, float distance);
        // Inlined into the free console handler at CD2 0x82534858.
        void ToggleFlag() { m_byteCC0 = !m_byteCC0; }
        // CD2 0x825371F0: rebuilds the camera basis vectors; called by SetCameraParams. Name ours.
        void InitCameraBasis();
        // The console handler at CD2 0x825348A0 stores the parsed parameters directly.
        friend void SetCameraParams(void *, wchar_t *);
        friend void SelectLocalPlayerCamera();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcVirtualCameraClass;
        static Fun_Runtime::cClass &StaticCreateClass();
    private:
        unsigned char m_byte124;                    // 0x124, cleared by vf141
        unsigned char m_unmodelled125[0x350 - 0x125];
        unsigned char m_byte350;                    // 0x350, camera-in-use flag read by SelectLocalPlayerCamera
        unsigned char m_unmodelled351[0x370 - 0x351];
        PLAYER::cPlayer *m_pTarget370;              // 0x370, followed player read by SelectLocalPlayerCamera
        unsigned char m_unmodelled374[0x4E5 - 0x374];
        unsigned char m_byte4E5;                    // 0x4E5
        unsigned char m_unmodelled4E6[0x7BC - 0x4E6];
        int m_word7BC;                              // 0x7BC, camera mode (0x11 = fixed in UpdateDistanceScale)
        unsigned char m_unmodelled7C0[0x7C4 - 0x7C0];
        int m_word7C4;                              // 0x7C4, set to 2 by vf141
        unsigned char m_unmodelled7C8[0x824 - 0x7C8];
        float m_f824;                               // 0x824, blended distance output
        float m_f828;                               // 0x828, console-set camera parameter
        float m_f82C;                               // 0x82C, console-set camera parameter
        float m_f830;                               // 0x830, console-set camera parameter
        float m_f834;                               // 0x834, console-set camera parameter
        float m_f838;                               // 0x838, console-set camera parameter
        float m_f83C;                               // 0x83C, initialised when it is zero
        unsigned char m_unmodelled840[0x870 - 0x840];
        int m_word870;                              // 0x870, cleared by SetCameraParams
        unsigned char m_unmodelled874[0x880 - 0x874];
        float m_f880;                               // 0x880, blend range outside the fixed mode
        unsigned char m_unmodelled884[0x888 - 0x884];
        float m_f888;                               // 0x888, near blend scale
        float m_f88C;                               // 0x88C, far blend scale
        float m_f890;                               // 0x890, blend threshold distance
        unsigned char m_unmodelled894[0x8A4 - 0x894];
        float m_f8A4;                               // 0x8A4, blend range in the fixed mode
        unsigned char m_unmodelled8A8[0xCC0 - 0x8A8];
        unsigned char m_byteCC0;                    // 0xCC0, toggled by ToggleCameraFlag
        unsigned char m_unmodelledCC1[0xF10 - 0xCC1];
        CD2_LAYOUT_CHECKS(cVirtualCamera, CD2_SIZE(cVirtualCamera, 0xF10)
            CD2_OFFSET(cVirtualCamera, m_byte124, 0x124)
            CD2_OFFSET(cVirtualCamera, m_byte350, 0x350)
            CD2_OFFSET(cVirtualCamera, m_pTarget370, 0x370)
            CD2_OFFSET(cVirtualCamera, m_byte4E5, 0x4E5)
            CD2_OFFSET(cVirtualCamera, m_word7BC, 0x7BC)
            CD2_OFFSET(cVirtualCamera, m_word7C4, 0x7C4)
            CD2_OFFSET(cVirtualCamera, m_f824, 0x824)
            CD2_OFFSET(cVirtualCamera, m_f828, 0x828)
            CD2_OFFSET(cVirtualCamera, m_f82C, 0x82C)
            CD2_OFFSET(cVirtualCamera, m_f830, 0x830)
            CD2_OFFSET(cVirtualCamera, m_f834, 0x834)
            CD2_OFFSET(cVirtualCamera, m_f838, 0x838)
            CD2_OFFSET(cVirtualCamera, m_f83C, 0x83C)
            CD2_OFFSET(cVirtualCamera, m_word870, 0x870)
            CD2_OFFSET(cVirtualCamera, m_f880, 0x880)
            CD2_OFFSET(cVirtualCamera, m_f888, 0x888)
            CD2_OFFSET(cVirtualCamera, m_f88C, 0x88C)
            CD2_OFFSET(cVirtualCamera, m_f890, 0x890)
            CD2_OFFSET(cVirtualCamera, m_f8A4, 0x8A4)
            CD2_OFFSET(cVirtualCamera, m_byteCC0, 0xCC0))
    };

    // CD2 0x82471410: finds the active camera in the camera manager's list (null when there is none).
    // It is owned by another source file; the name is ours.
    cVirtualCamera *RetActiveCamera();
}

#endif // UNKNOWN_CVIRTUALCAMERA_H
