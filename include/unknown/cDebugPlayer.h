#include "gom/non_game_base.h"
#include "rws/attributes.h"
// unknown::cDebugPlayer (Crackdown 2): STAND-IN; derived storage is not modelled yet.
// Base cNonGameBase: CD2's inheritance registrar names it, and the destructor 0x82714730 restores only cNonGameBase's subobject vtables before calling ~cNonGameBase.
// StaticCreateClass (0x827147F8) builds cClass(0x63D, "cDebugPlayer", 0x190); 0x190 is the size its registrar gives.
#ifndef UNKNOWN_CDEBUGPLAYER_H
#define UNKNOWN_CDEBUGPLAYER_H

#include "fun_runtime/class.h"
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/vec3.h"

namespace unknown
{
    // CD2 0x830997B0: the debug helicam's field of view, 72 degrees in .data.
    // Written by the "helifov" console command; the name is ours.
    extern float g_fHelicamFOV;
    class cDebugPlayer : public cNonGameBase
    {
    public:
        // CD2 table 0x8213A438 has 70 primary slots. The matrix at 0xE0 has four
        // OldVec3 rows; slot 68 returns its position row (0x110). Name is ours.
        virtual Fun_Runtime::OldVec3 RetHelicamPosition() const; // primary slot 68
        virtual void vf69(); // primary slot 69

        // CD2 0x82714D38: the allocation factory calls this constructor out of line.
        cDebugPlayer();
        // CD2 0x82714668: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x82714678: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        // CD2 0x82714730.
        virtual ~cDebugPlayer();
        // CD2 0x82715180: primary slot 6 (Term); the destructor calls it.
        virtual Fun_Runtime::RetVal Term();
        // CD2 0x82714A10/0x82714A68: console commands registered by the constructor
        // (CD2 0x825D0E00 takes this callback shape). Names ours.
        static void SetHelicamSpinRadius(void *pObjectUntyped, wchar_t *sArgs);
        static void SetHelicamSpinSpeed(void *pObjectUntyped, wchar_t *sArgs);
        // CD2 0x82714AC0: console command "Spinning Helicam" on/off. Name ours.
        static void ToggleSpinningHelicam(void *pObjectUntyped, wchar_t *sArgs);
        // CD2 0x82714B58: console command "helifov". Name ours.
        static void SetHelicamFOV(void *pObjectUntyped, wchar_t *sArgs);
        // CD2 0x82714720: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcDebugPlayerClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        // Descriptor and factory allocation agree on the complete size; own fields remain unrecovered
        // between the typed members discovered by CD2's code (console commands and slot 68).
        unsigned char m_unmodelled7C[0x110 - 0x7C];
        Fun_Runtime::OldVec3 m_HelicamPosition;             // 0x110: fourth matrix row (slot 68)
        unsigned char m_unmodelled120[0x15C - 0x120];
        bool m_bSpinningHelicam;                            // 0x15C, name ours (console toggle)
        unsigned char m_unmodelled15D[0x160 - 0x15D];
        Fun_Runtime::Vec3 m_HelicamSpinCenter;               // 0x160: ctor stores three floats
        float m_fHelicamSpinRadius;                         // 0x170, name ours (console message)
        float m_fHelicamSpinSpeed;                          // 0x174, name ours (console message)
        unsigned char m_unmodelled178[0x190 - 0x178];
        // CD2: cDebugPlayer's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x82715470
        virtual Fun_Runtime::RetVal Init(RWS::CAttributePacket const &); // 5: 0x82715070
        virtual bool HandleDataInNewDesignBuild(); // 9: 0x8288FB78
        virtual void GetActivityVolumeAttachMtx(Fun_Runtime::Mtx &mAttach); // 50: 0x82715908
        virtual int RetUniqueID(); // CEventHandler 1: 0x82604E70
        virtual void HandleEvents(RWS::CMsg &); // CEventHandler 5: 0x82715208
    private:
        CD2_LAYOUT_CHECKS(cDebugPlayer,
            CD2_SIZE(cDebugPlayer, 0x190)
            CD2_OFFSET(cDebugPlayer, m_HelicamPosition, 0x110)
            CD2_OFFSET(cDebugPlayer, m_bSpinningHelicam, 0x15C)
            CD2_OFFSET(cDebugPlayer, m_HelicamSpinCenter, 0x160)
            CD2_OFFSET(cDebugPlayer, m_fHelicamSpinRadius, 0x170)
            CD2_OFFSET(cDebugPlayer, m_fHelicamSpinSpeed, 0x174))
    };
}

#endif // UNKNOWN_CDEBUGPLAYER_H
