// VFX::cPostProcessEffectsControl (Crackdown 2): name, bases and constructor from RuffKing (VFX/cPostProcessEffects.h);
// size 0x1C from its class registrar. MakeNew (0x827A4E30) inlines the constructor: the attribute handler's fields at
// 4..0x14, RWS::CEventHandler's table 0x820FAD9C at +0x18, then this class's tables 0x82003338 (primary) and 0x8214D8D0
// (event handler); it makes sure the effect list exists and links RWS::iMsgRunningTick with priority 0x8000, as
// unknown::cNoiseVolumesControl does. The deleting destructor (0x827A5240) destroys the list and unlinks the message.
#ifndef VFX_cPostProcessEffectsControl_H
#define VFX_cPostProcessEffectsControl_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "rws/logic.h"
#include "VFX/cPostProcessEffects.h"
#include "cd2/layout.h"

namespace VFX
{
    class cPostProcessEffectsControl : public RWS::CAttributeHandler, public RWS::CEventHandler
    {
    public:
        // CD2's MakeNew inlines this constructor (docs/matching-notes.md, Inlining).
        __forceinline cPostProcessEffectsControl(const RWS::CAttributePacket &)
        {
            cPostProcessEffects::GetInstance();
            LinkMsg(RWS::iMsgRunningTick, 0, 0x8000);
        }
        // Defined in src/VFX/cPostProcessEffectsControl.cpp: CD2's deleting destructor (0x827A5240) contains its body.
        virtual ~cPostProcessEffectsControl();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Primary slot 11.
        virtual const char *RetClassName() const;
        // Primary slot 12: CD2's shared empty body 0x8273FBA8.
        virtual void Destruct();
        // CEventHandler slot 5: CD2's shared empty body 0x82580578.
        virtual void HandleEvents(RWS::CMsg &) {}

        CD2_LAYOUT_CHECKS(cPostProcessEffectsControl,
            CD2_SIZE(cPostProcessEffectsControl, 0x1C))
    };
}

#endif
