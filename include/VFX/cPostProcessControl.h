// VFX::cPostProcessControl (Crackdown 2): name, bases and constructor from RuffKing (VFX/PostProcess.h); size 0x1C
// from its class registrar. MakeNew (0x827DB230) inlines the constructor exactly as cPostProcessEffectsControl's does
// (tables 0x82002FCC and 0x821518F4 here): it makes sure the post process exists and links RWS::iMsgRunningTick with
// priority 0x8000. The deleting destructor (0x827DBE30) destroys the post process and unlinks the message.
#ifndef VFX_cPostProcessControl_H
#define VFX_cPostProcessControl_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "rws/logic.h"
#include "VFX/cPostProcess.h"
#include "cd2/layout.h"

namespace VFX
{
    class cPostProcessControl : public RWS::CAttributeHandler, public RWS::CEventHandler
    {
    public:
        // CD2's MakeNew inlines this constructor (docs/matching-notes.md, Inlining).
        __forceinline cPostProcessControl(const RWS::CAttributePacket &)
        {
            cPostProcess::GetInstance();
            LinkMsg(RWS::iMsgRunningTick, 0, 0x8000);
        }
        // Defined in src/VFX/cPostProcessControl.cpp: CD2's deleting destructor (0x827DBE30) contains its body.
        virtual ~cPostProcessControl();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Primary slot 1: CD2 0x827DBED0 (not matched yet).
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        // Primary slot 11.
        virtual const char *RetClassName() const;
        // Primary slot 12: CD2's shared empty body 0x8273FBA8.
        virtual void Destruct();
        // CEventHandler slot 5: CD2's shared empty body 0x82580578.
        virtual void HandleEvents(RWS::CMsg &) {}

        CD2_LAYOUT_CHECKS(cPostProcessControl,
            CD2_SIZE(cPostProcessControl, 0x1C))
    };
}

#endif
