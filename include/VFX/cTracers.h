#ifndef VFX_cTracers_H
#define VFX_cTracers_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "fun_runtime/class.h"
#include "gom/non_game_base.h"

namespace VFX
{
    // Known wrong, left for a structural fix: RuffKing derives cTracers from cNonGameBase and GDb::cDebugPageHandler; CD2 registers
    // only cNonGameBase (0x83008808). If the second base is there, its vptr sits in the unmodelled bytes after 0x7C.
    class cTracers : public cNonGameBase
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTracersClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x827B98B8 / 0x827B98C8: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
    public:
        // Out of line: CD2 0x827B9A20 (MakeNew calls it).
        cTracers();

    private:
        // CD2 0x827BB598 / 0x827BB620: console-command handlers, named after RuffKing's SetTrails/SetTracers.
        static void SetTrails(void *object, wchar_t *cmdLine);
        static void SetTracers(void *object, wchar_t *cmdLine);
        // CD2 0x8377B092 / 0x8377B093 (adjacent bytes): the flags the handlers set and Render reads.
        static bool m_bRenderTrails;
        static bool m_bRenderTracers;

        unsigned char m_unmodelled7C[0x138 - 0x7C];

        CD2_LAYOUT_CHECKS(cTracers, CD2_SIZE(cTracers, 0x138))

    };
}

#endif
