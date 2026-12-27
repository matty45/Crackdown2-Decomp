// STAND-IN: the class is in neither reference build; the name is CD2's (RetClassName 0x82799390 and its class
// registrar, size 0x1C). MakeNew (0x827992E8) inlines the constructor: the attribute handler's fields at 4..0x14,
// RWS::CEventHandler's base table 0x820FAD9C at +0x18, then this class's tables 0x8200329C (primary, 13 slots) and
// 0x8214D434 (event handler). It creates the noise-volumes manager singleton and links RWS::iMsgRunningTick with
// priority 0x8000. The deleting destructor (0x8279DA50) unlinks it and deletes the singleton.
#ifndef unknown_cNoiseVolumesControl_H
#define unknown_cNoiseVolumesControl_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "rws/logic.h"
#include "cd2/layout.h"

namespace unknown
{
    struct cNoiseVolumesManager;
    cNoiseVolumesManager *RetNoiseVolumesManager();

    class cNoiseVolumesControl : public RWS::CAttributeHandler, public RWS::CEventHandler
    {
    public:
        // CD2's MakeNew inlines this constructor (docs/matching-notes.md, Inlining).
        __forceinline cNoiseVolumesControl()
        {
            RetNoiseVolumesManager();
            LinkMsg(RWS::iMsgRunningTick, 0, 0x8000);
        }
        // Defined inline in src/cNoiseVolumesControl.cpp: CD2's deleting destructor (0x8279DA50) contains its body.
        virtual ~cNoiseVolumesControl();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x8279DAF0: primary slot 1.
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        // Primary slot 11.
        virtual const char *RetClassName() const;
        // Primary slot 12: CD2's shared empty body 0x8273FBA8.
        virtual void Destruct();
        // CEventHandler slot 5: CD2's shared empty body 0x82580578.
        virtual void HandleEvents(RWS::CMsg &) {}

        CD2_LAYOUT_CHECKS(cNoiseVolumesControl,
            CD2_SIZE(cNoiseVolumesControl, 0x1C))
    };
}

#endif
