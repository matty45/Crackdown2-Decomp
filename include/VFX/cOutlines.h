#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cOutlines (Crackdown 2): STAND-IN for the class name only. Base cNonGameBase, as in RuffKing's header;
// RetClassName (0x827A0BE0) is slot 11 of the vtable at 0x82008E18, as cNonGameBase's RetClassName.
#ifndef VFX_COUTLINES_H
#define VFX_COUTLINES_H

#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include <vectorintrinsics.h>

namespace VFX
{
    // CD2's destructor (0x827A0DE8) restores cDebugPageHandler's table 0x8212DC9C at +0x7C, the
    // same 4-byte secondary base cProjectedDecal and cZoneManager have there.
    class cOutlines : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcOutlinesClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x827A0B28 / 0x827A0B38: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
    public:
        // Out of line: CD2 0x821D5398 (MakeNew calls it).
        cOutlines();
        // CD2 0x827A3390: console command registered by the constructor; name from RuffKing's header.
        static void EnableAfterlightTiming(void *pObjectUntyped, wchar_t *sArgs);
        // CD2 0x827A1058: HandleAttributes' colour case; name from RuffKing's header.
        static void GetAsColour(__vector4 *v, RWS::CAttributeCommandIterator &attr_it);

    private:
        // Own data 0x80..0x44B (textures, shaders, tile buffers, PS parameters) is not modelled yet.
        unsigned char m_unmodelled80[0x44C - 0x80];
        bool m_EnableAfterlightGPUTiming; // 0x44C (RuffKing 0x49C; CD2's class is 0x50 smaller)
        unsigned char m_unmodelled44D[0x460 - 0x44D];

        CD2_LAYOUT_CHECKS(cOutlines,
            CD2_SIZE(cOutlines, 0x460)
            CD2_OFFSET(cOutlines, m_EnableAfterlightGPUTiming, 0x44C))

    };
}

#endif // VFX_COUTLINES_H
