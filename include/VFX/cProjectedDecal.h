#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cProjectedDecal (Crackdown 2): STAND-IN for the class name only. Base cNonGameBase, as in RuffKing's header;
// RetClassName (0x827A5688) is slot 11 of the vtable at 0x820099E0, as cNonGameBase's RetClassName.
#ifndef VFX_CPROJECTEDDECAL_H
#define VFX_CPROJECTEDDECAL_H

#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"

namespace VFX
{
    // CD2 0x827A6678 installs the derived cDebugPageHandler table 0x82000CB0 at +0x7C, so this base is
    // GDb::cDebugPageHandler (the same 4-byte secondary base cZoneManager has there).
    class cProjectedDecal : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcProjectedDecalClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x827A55D0 / 0x827A55E0: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x827A7280: virtual slot 1 of the table at 0x820099E0. Names from RuffKing's header.
        virtual void HandleAttributes(const RWS::CAttributePacket &attributes);
        // CD2 0x827A6F38: rebuilds the decal buffers; HandleAttributes calls it after CMD_MaxDecals.
        void InitBuffers();
        // RuffKing's attribute command ids (CD2's switch uses 0..4).
        enum LoadParameterTypes
        {
            CMD_MaxDecals = 0,
            CMD_DecalFadeNear = 1,
            CMD_DecalFadeFar = 2,
            CMD_DecalFadeTime = 3,
            CMD_FalloffPower = 4,
            SIZE_ATTRIBUTE = 5,
            LAST_ATTRIBUTE = 0x7FFFFFFF,
        };
    public:
        // Out of line: CD2 0x827A6678 (MakeNew calls it).
        cProjectedDecal();

        // Console-command callbacks the constructor (0x827A6678) registers; names from RuffKing's header.
        static void SetDecalFalloff(void *pObjectUntyped, wchar_t *sArgs);
        static void SetDecalRange(void *pObjectUntyped, wchar_t *sArgs);
        static void SetDecalFade(void *pObjectUntyped, wchar_t *sArgs);
        static void Pause(void *pObjectUntyped, wchar_t *sArgs);

    private:
        // CD2 0x827A6678 initializes 0x80..0x98; RuffKing's names, shifted by the larger cNonGameBase.
        unsigned int m_MaxDecals;        // 0x80
        unsigned int m_DecalBufferSize;  // 0x84
        float m_FadeNear;                // 0x88
        float m_FadeFar;                 // 0x8C
        float m_FadeTime;                // 0x90
        float m_Time;                    // 0x94
        float m_FalloffPower;            // 0x98
        // Members 0x9C..0x167 (shader pointers, vertex buffers, decal arrays, console commands) are not modelled yet.
        unsigned char m_unmodelled9C[0x168 - 0x9C];
        bool m_Paused;                   // 0x168 (constructor zeroes it; Update 0x827A7498 tests it)
        unsigned char m_unmodelled169[0x28C - 0x169];

        CD2_LAYOUT_CHECKS(cProjectedDecal,
            CD2_SIZE(cProjectedDecal, 0x28C)
            CD2_OFFSET(cProjectedDecal, m_MaxDecals, 0x80)
            CD2_OFFSET(cProjectedDecal, m_DecalBufferSize, 0x84)
            CD2_OFFSET(cProjectedDecal, m_FadeNear, 0x88)
            CD2_OFFSET(cProjectedDecal, m_FadeFar, 0x8C)
            CD2_OFFSET(cProjectedDecal, m_FadeTime, 0x90)
            CD2_OFFSET(cProjectedDecal, m_Time, 0x94)
            CD2_OFFSET(cProjectedDecal, m_FalloffPower, 0x98)
            CD2_OFFSET(cProjectedDecal, m_Paused, 0x168))

    };

    // CD2 0x827A5698: the largest vertical extent among the current decal type's tiling rects.
    unsigned int GetMaxDecalTileExtent();
}

#endif // VFX_CPROJECTEDDECAL_H
