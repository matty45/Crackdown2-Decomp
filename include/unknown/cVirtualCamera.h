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
#include "fun_runtime/vec2.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/map.h"
#include "fun_runtime/string.h"
#include "PHYSICS/cBody.h"

namespace PLAYER { class cPlayer; }
namespace Cam { class cCameraManager; }

namespace unknown
{
    class cVirtualCamera;
    // A frustum plane, 0x30 bytes: CD2's frustum test (0x825370B8) reads a normal at +0 and a
    // signed distance at +0x10 from each of six 0x30-byte entries. The type and names are ours.
    class cCameraPlane
    {
    public:
        Fun_Runtime::OldVec3 m_vNormal;
        float m_fDistance;
        unsigned char m_unmodelled14[0x30 - 0x14];
        CD2_LAYOUT_CHECKS(cCameraPlane, CD2_SIZE(cCameraPlane, 0x30)
            CD2_OFFSET(cCameraPlane, m_vNormal, 0x0)
            CD2_OFFSET(cCameraPlane, m_fDistance, 0x10))
    };
    // A bounding sphere: centre at +0 and radius at +0x10. CD2's frustum test and its caller
    // 0x82531960 build it on the stack. The type and names are ours.
    class cCameraSphere
    {
    public:
        Fun_Runtime::OldVec3 m_vCenter;
        float m_fRadius;
        CD2_LAYOUT_CHECKS(cCameraSphere, CD2_SIZE(cCameraSphere, 0x14)
            CD2_OFFSET(cCameraSphere, m_fRadius, 0x10))
    };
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
    // CD2 0x82534300: console handler toggling the debug camera activity volume. Name ours.
    void ToggleDebugCameraVolume(void *, wchar_t *);
    void ToggleCameraSmoothing(void *, wchar_t *);
    void ToggleH2HCamera(void *, wchar_t *);
    // CD2 0x82534858: toggles one camera byte. Both the function and the field names are ours.
    void ToggleCameraFlag();
    // CD2 0x82534400 and 0x825342D0: console handlers, and 0x82534458, which the first one calls. Names ours.
    void ToggleFlyCamera(void *, wchar_t *);
    void SetCameraMode15(void *, wchar_t *);
    bool ToggleFlyCameraMode();
    // CD2 0x825348A0: console handler that reads five floats and stores them on the active camera. Name ours.
    void SetCameraParams(void *, wchar_t *);
    // CD2 0x8220F410: hands the camera selected at CD2 0x825343A8 to its owner. Name ours.
    void ActivateCamera(class cVirtualCamera *);
    // CD2 0x8252E088: direction to pitch/yaw in degrees. Name ours.
    void CalcDirectionAngles(const Fun_Runtime::Vec3 &, const Fun_Runtime::Vec3 &, float *, float *);
    // CD2 0x832B71D8: 1280.0f, in another object's data; seven functions read it and none writes it. Name ours.
    extern float g_fScreenWidth;
    // CD2 0x8252E160: the same for the direction a matrix faces, modulo 180 degrees. Name ours.
    void CalcMatrixAngles(const Fun_Runtime::Mtx &, float *, float *);

    // CD2 0x825343A8: passes the camera following the local player. Name ours.
    void SelectLocalPlayerCamera();
    // CD2 0x82534550: console handler that moves the fly camera to the local player's second control. Name ours.
    void ToggleSecondControlFlyCamera(void *, wchar_t *);
    // CD2 0x82534698: companion handler that also resets both cameras' debug volumes. Name ours.
    void SetSecondControlFlyCamera(void *, wchar_t *);
    // CD2 0x8252E760: rebuilds a camera from a matrix. The name is ours; the body is still open.
    void SetCameraFromMatrix(cVirtualCamera *, const Fun_Runtime::Mtx *, bool);
    // CD2 0x82388AC0: camera-manager reset helper outside the scaffolded files.
    void Ext_82388AC0();
    // CD2 0x83800A7C: the second-control flag. Descriptive name ours.
    extern bool g_bCameraControlActive;
    // CD2 0x823632D0: the camera-mode change ChangeMode forwards to. It lies outside the scaffolded
    // ranges, so its definition is external; the name is ours.
    void Ext_823632D0(class cVirtualCamera *camera, int mode);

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
        // CD2 0x8252E910: applies the stored mode, then flags the local player's camera state. Name ours.
        void ApplyCameraMode();
        // CD2 0x8252D5C0: stores the flag at 0x352 and rebuilds the debug camera volume. Descriptive name ours.
        void SetDebugVolume(bool);
        cVirtualCamera(); // CD2 0x8230C710, out of line
        void ToggleByte4E5();
        // CD2 0x8252CDE0: the point on the view plane at the two offsets below. Name ours. Inline, as in RuffKing, whose
        // cPlayerTargeting::DoTargetingTrace expands it: CD2's calls it and keeps no value in a volatile register across
        // the call, as the compiler does only around an inline function's copy.
        Fun_Runtime::Vec3 CalcCameraPoint() const
        {
            Fun_Runtime::Vec3 vPoint = m_Transform.GetPos();
            vPoint += m_Transform.GetRight() * m_f874;
            vPoint += m_Transform.GetUp() * m_f878;
            return vPoint;
        }
        // CD2 0x82536C50: leaves the debug volume, applies the stored mode and posts a camera
        // animation event when the AI event queue has room. Descriptive name ours.
        void PostCameraAnimationEvent();
        // CD2 0x82533738, registered as the script method "WarpToLookAt" (RegisterMethods 0x8252CF20); its invoke
        // (0x82537A68) reads two vectors. Parameter names ours.
        void WarpToLookAt(Fun_Runtime::OldVec3 vPosition, Fun_Runtime::OldVec3 vLookAt);
        // CD2 0x8252CDD0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8252CDC0: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x8252CD08 / 0x8252CD18: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x8252D5A8: first virtual after cGameBase's 141 slots (primary slot 141). Name ours.
        virtual void vf141();
        // CD2 0x825370B8: bounding-sphere versus the six frustum planes; 2 inside, 1 crossing, 0 outside.
        // The name is ours.
        int TestFrustum(const cCameraSphere &) const;
        // CD2 0x82537168: blends a distance output from the camera range at the given distance.
        // Descriptive name ours; the fields it touches are unrecovered (their names ours).
        void UpdateDistanceScale(float amount, float distance);
        // CD2 0x825304D8: the followed player's post-transform fighting skill, as a 0-based index.
        // The step from 1..5 to 0..4 and the skill slot are CD2's; the descriptive name is ours.
        char RetTargetFightingSkillIndex() const;
        // Inlined into the free console handler at CD2 0x82534858.
        void ToggleFlag() { m_byteCC0 = !m_byteCC0; }
        // The camera's transform; its users test the address (0x823925F8, 0x82709A24). Name ours.
        const Fun_Runtime::Mtx *RetCameraMatrix() const { return &m_Transform; }
        // The camera mode word; cPlayer::IsCameraCutActive reads it (CD2 0x82725AA8). Name ours.
        int RetCameraMode() const { return m_word7BC; }
        // CD2 0x8252C628 / 0x8252C678 read these two fields directly; accessor names ours.
        unsigned char RetInUseFlag() const { return m_byte350; }
        PLAYER::cPlayer *RetTargetPlayer() const { return m_pTarget370; }
        // CD2 0x82723CD0 (cPlayer::UpdateCameraMode) tests this against 3 before using RetCameraMode(). Name ours.
        int RetCameraState() const { return m_word7B4; }
        void SetCameraState(int nState) { m_word7B4 = nState; }
        // CD2 0x82537360: the screen position, in pixels of a 1280 x 720 screen, of a point in the world. Name ours.
        void ProjectPoint(Fun_Runtime::Vec2 &vScreen, const Fun_Runtime::Vec3 &vPoint) const;
        // CD2 0x825371F0: copies one camera vector and draws three random shake offsets; called by
        // SetCameraParams. Name ours.
        void InitCameraBasis();
        // CD2 0x82536AD0: the entry "BoxSpin_anim.anm" in the camera's animation map at 0x76C.
        // The function and field names are ours; the key string and map lookup are CD2's.
        void *RetBoxSpinAnimation() const;

        // The console handler at CD2 0x825348A0 stores the parsed parameters directly.
        friend void SetCameraParams(void *, wchar_t *);
        friend void SelectLocalPlayerCamera();
        friend void ToggleDebugCameraVolume(void *, wchar_t *);
        friend void ToggleSecondControlFlyCamera(void *, wchar_t *);
        friend void SetSecondControlFlyCamera(void *, wchar_t *);
        friend bool ToggleFlyCameraMode();
        // CD2 0x8252C678 reads the followed-player pointer directly (null test compiles unsigned).
        friend class Cam::cCameraManager;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcVirtualCameraClass;
        static Fun_Runtime::cClass &StaticCreateClass();
    private:
        unsigned char m_byte124;                    // 0x124, cleared by vf141
        unsigned char m_unmodelled125[0x130 - 0x125];
        // CD2 0x825370B8 tests a point against six 0x30-byte planes starting here.
        cCameraPlane m_aFrustumPlanes[6]; // 0x130
        unsigned char m_unmodelled250[0x280 - 0x250];
        Fun_Runtime::Mtx m_ViewMatrix;               // 0x280, world to view, scaled for the projection (ProjectPoint)
        unsigned char m_unmodelled2C0[0x340 - 0x2C0];
        // CD2 0x8252DB88 stores 0.0f here when mode 0x18 is entered outside a mini-game session.
        float m_f340;
        unsigned char m_unmodelled344[0x350 - 0x344];
        unsigned char m_byte350;                    // 0x350, camera-in-use flag read by SelectLocalPlayerCamera
        unsigned char m_unmodelled351[0x352 - 0x351];
        unsigned char m_byte352;                    // 0x352, debug camera activity volume toggled by 0x82534300
        unsigned char m_unmodelled353[0x370 - 0x353];
        PLAYER::cPlayer *m_pTarget370;              // 0x370, followed player read by SelectLocalPlayerCamera
        unsigned char m_unmodelled374[0x4E5 - 0x374];
        unsigned char m_byte4E5;                    // 0x4E5
        // CD2 0x8252DB88 sets this from the mode after the change (0 for the flat mode set, 1 for 13/14).
        unsigned char m_byte4E6;                    // 0x4E6
        unsigned char m_unmodelled4E7[0x70C - 0x4E7];
        float m_f70C;                                // 0x70C, blend scale read by 0x82530800
        unsigned char m_unmodelled710[0x76C - 0x710];
        // CD2 0x82536AD0 looks "BoxSpin_anim.anm" up in this map (0x76C); its value is a pointer.
        Fun_Runtime::cMap<Fun_Runtime::cString, void *> m_BoxSpinAnimations;
        unsigned char m_unmodelled778[0x784 - 0x778];
        int m_word784;                               // 0x784, camera mode applied by 0x82536C50
        unsigned char m_unmodelled788[0x7B4 - 0x788];
        int m_word7B4;                               // 0x7B4, tested by 0x8252E910
        unsigned char m_unmodelled7B8[0x7BC - 0x7B8];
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
        Fun_Runtime::Vec3 m_v840;                   // 0x840, copied to m_v850 by InitCameraBasis
        Fun_Runtime::Vec3 m_v850;                   // 0x850
        float m_f860;                               // 0x860, random shake offset (InitCameraBasis)
        float m_f864;                               // 0x864
        float m_f868;                               // 0x868
        unsigned char m_unmodelled86C[0x870 - 0x86C];
        int m_word870;                              // 0x870, cleared by SetCameraParams
        float m_f874;                               // 0x874, view-plane offset scaled by the right row
        float m_f878;                               // 0x878, view-plane offset scaled by the up row
        unsigned char m_unmodelled87C[0x880 - 0x87C];
        float m_f880;                               // 0x880, blend range outside the fixed mode
        unsigned char m_unmodelled884[0x888 - 0x884];
        float m_f888;                               // 0x888, near blend scale
        float m_f88C;                               // 0x88C, far blend scale
        float m_f890;                               // 0x890, blend threshold distance
        unsigned char m_unmodelled894[0x8A4 - 0x894];
        float m_f8A4;                               // 0x8A4, blend range in the fixed mode
        unsigned char m_unmodelled8A8[0x9D0 - 0x8A8];
        int m_word9D0;                               // 0x9D0, camera mode applied by 0x8252E910 (name ours)
        unsigned char m_unmodelled9D4[0xB50 - 0x9D4];
        // CD2 0x82530800 indexes these 16-byte entries by 5 * m_wordF08 + the fighting-skill index.
        Fun_Runtime::Vec3 m_aTargetPositions[23];   // 0xB50, ends at 0xCC0
        unsigned char m_byteCC0;                    // 0xCC0, toggled by ToggleCameraFlag
        unsigned char m_unmodelledCC1[0xE80 - 0xCC1];
        // CD2 0x8252DB88 clears this safe pointer when mode 0x18 is entered outside a mini-game
        // session; 0xE80 is the typed safe-pointer table 0x82155680 in CD2's data.
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_BodyPointer; // 0xE80
        unsigned char m_unmodelledE90[0xEF8 - 0xE90];
        float m_fEF8;                               // 0xEF8, set from 0xCBC by 0x82530CC0
        unsigned char m_unmodelledEFC[0xF04 - 0xEFC];
        unsigned char m_byteF04;                    // 0xF04, cleared by 0x82530CC0
        unsigned char m_unmodelledF05[0xF06 - 0xF05];
        unsigned char m_byteF06;                    // 0xF06, chooses the aim-position branch
        unsigned char m_unmodelledF07[0xF08 - 0xF07];
        int m_wordF08;                              // 0xF08, target index read by 0x82530800
        unsigned char m_unmodelledF0C[0xF10 - 0xF0C];
        CD2_LAYOUT_CHECKS(cVirtualCamera, CD2_SIZE(cVirtualCamera, 0xF10)
            CD2_OFFSET(cVirtualCamera, m_byte124, 0x124)
            CD2_OFFSET(cVirtualCamera, m_ViewMatrix, 0x280)
            CD2_OFFSET(cVirtualCamera, m_f340, 0x340)
            CD2_OFFSET(cVirtualCamera, m_BodyPointer, 0xE80)
            CD2_OFFSET(cVirtualCamera, m_aFrustumPlanes, 0x130)
            CD2_OFFSET(cVirtualCamera, m_byte350, 0x350)
            CD2_OFFSET(cVirtualCamera, m_byte352, 0x352)
            CD2_OFFSET(cVirtualCamera, m_pTarget370, 0x370)
            CD2_OFFSET(cVirtualCamera, m_BoxSpinAnimations, 0x76C)
            CD2_OFFSET(cVirtualCamera, m_f70C, 0x70C)
            CD2_OFFSET(cVirtualCamera, m_aTargetPositions, 0xB50)
            CD2_OFFSET(cVirtualCamera, m_fEF8, 0xEF8)
            CD2_OFFSET(cVirtualCamera, m_byteF04, 0xF04)
            CD2_OFFSET(cVirtualCamera, m_byteF06, 0xF06)
            CD2_OFFSET(cVirtualCamera, m_wordF08, 0xF08)
            CD2_OFFSET(cVirtualCamera, m_byte4E5, 0x4E5)
            CD2_OFFSET(cVirtualCamera, m_byte4E6, 0x4E6)
            CD2_OFFSET(cVirtualCamera, m_word7B4, 0x7B4)
            CD2_OFFSET(cVirtualCamera, m_word7BC, 0x7BC)
            CD2_OFFSET(cVirtualCamera, m_word7C4, 0x7C4)
            CD2_OFFSET(cVirtualCamera, m_word784, 0x784)
            CD2_OFFSET(cVirtualCamera, m_f824, 0x824)
            CD2_OFFSET(cVirtualCamera, m_f828, 0x828)
            CD2_OFFSET(cVirtualCamera, m_f82C, 0x82C)
            CD2_OFFSET(cVirtualCamera, m_f830, 0x830)
            CD2_OFFSET(cVirtualCamera, m_f834, 0x834)
            CD2_OFFSET(cVirtualCamera, m_f838, 0x838)
            CD2_OFFSET(cVirtualCamera, m_f83C, 0x83C)
            CD2_OFFSET(cVirtualCamera, m_v840, 0x840)
            CD2_OFFSET(cVirtualCamera, m_v850, 0x850)
            CD2_OFFSET(cVirtualCamera, m_f860, 0x860)
            CD2_OFFSET(cVirtualCamera, m_f864, 0x864)
            CD2_OFFSET(cVirtualCamera, m_f868, 0x868)
            CD2_OFFSET(cVirtualCamera, m_word870, 0x870)
            CD2_OFFSET(cVirtualCamera, m_word9D0, 0x9D0)
            CD2_OFFSET(cVirtualCamera, m_f880, 0x880)
            CD2_OFFSET(cVirtualCamera, m_f874, 0x874)
            CD2_OFFSET(cVirtualCamera, m_f878, 0x878)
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
