// unknown::cGodRaysControl (Crackdown 2): the class is in neither reference build; the name is CD2's (RetClassName
// 0x827964A8 and its class registrar, size 0x1C). MakeNew (0x82796400) inlines the constructor exactly as
// cNoiseVolumesControl's does (tables 0x82003000 and 0x8214D1FC here): it makes sure the god-rays manager exists and
// links RWS::iMsgRunningTick with priority 0x8000. The deleting destructor (0x827982A0) deletes the manager singleton
// and unlinks the message.
#ifndef unknown_cGodRaysControl_H
#define unknown_cGodRaysControl_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "rws/logic.h"
#include "unknown/cGodRaysManager.h"
#include "cd2/layout.h"

namespace unknown
{
    class cGodRaysControl : public RWS::CAttributeHandler, public RWS::CEventHandler
    {
    public:
        // CD2's MakeNew inlines this constructor (docs/matching-notes.md, Inlining).
        __forceinline cGodRaysControl()
        {
            RetGodRaysManager();
            LinkMsg(RWS::iMsgRunningTick, 0, 0x8000);
        }
        // Defined in src/cGodRaysControl.cpp: CD2's deleting destructor (0x827982A0) contains its body.
        virtual ~cGodRaysControl();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Primary slot 1: CD2 0x82798340 (not matched yet).
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        // Primary slot 11.
        virtual const char *RetClassName() const;
        // Primary slot 12: CD2's shared empty body 0x8273FBA8.
        virtual void Destruct();
        // CEventHandler slot 5: CD2's shared empty body 0x82580578.
        virtual void HandleEvents(RWS::CMsg &) {}

        CD2_LAYOUT_CHECKS(cGodRaysControl,
            CD2_SIZE(cGodRaysControl, 0x1C))
    };
}

#endif
