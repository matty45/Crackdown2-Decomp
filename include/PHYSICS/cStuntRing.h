// PHYSICS::cStuntRing: STAND-IN, reference base order; CD2 factory and descriptor confirm size 0x1C0.
// CD2's destructor (0x82711E80) destroys Editor::cGUIDEventHandlerBase at 0x80 and Audio::cGameObject at 0x130, so
// those two members are modelled at CD2's offsets; the storage between them is not recovered.
#ifndef PHYSICS_CSTUNTRING_H
#define PHYSICS_CSTUNTRING_H

#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "gom/non_game_base.h"
#include "rws/systemcommands.h"
#include "editor/guid_event_handler.h"
#include "Audio/cGameObject.h"

namespace PHYSICS
{
    class cStuntRing;

    __declspec(align(16)) class cStuntRing : public RWS::CSystemCommands, public cNonGameBase
    {
    public:
        // CD2 0x82711CC0 is called out of line, without a packet.
        cStuntRing();
        virtual ~cStuntRing();
        virtual const char *RetClassName() const;
        // CD2 0x82711A60 / 0x82711A70: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x827123E8 and 0x82712660: the attribute handler and the packet-taking Term overload (a new vtable
        // slot 68, because it does not override cNonGameBase::Term()).
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual Fun_Runtime::RetVal Term(const RWS::CAttributePacket &);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcStuntRingClass;
    private:
        // CD2 leaves these four bytes after cNonGameBase before the handler (RuffKing's class has the same gap).
        unsigned char m_unknown7C[4];
        Editor::cGUIDEventHandler<cStuntRing> m_EventHandler;                    // CD2 0x80 (RuffKing 0xB0)
        unsigned char m_unmodelled94[0x130 - 0x94];
        // The reference ends with this audio object; CD2 places it 0x30 lower, ending the class at 0x1C0.
        Audio::cGameObject m_RingAudio;                                          // CD2 0x130 (RuffKing 0x160)
        CD2_LAYOUT_CHECKS(cStuntRing,
            CD2_SIZE(cStuntRing, 0x1C0)
            CD2_OFFSET(cStuntRing, m_EventHandler, 0x80)
            CD2_OFFSET(cStuntRing, m_RingAudio, 0x130))
    };
}

#endif // PHYSICS_CSTUNTRING_H
