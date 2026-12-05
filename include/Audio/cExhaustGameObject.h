// Audio::cExhaustGameObject (Crackdown 2): STAND-IN. RuffKing's cHelicopter holds this class
// (m_ExhaustWwiseGameObject) just before its engine flags and point-of-interest count; CD2's cHelicopter holds an
// Audio::cGameObject at the same place (0x1740, with m_nPoiCount at 0x17EA). CD2's table 0x8215A0CC keeps
// cGameObject's five slots and overrides only the destructor (deleting destructor 0x82832768), where RuffKing's class
// also overrides RetType and two descriptor getters. The destructor is inline: the helicopter destructors (0x826B9DE0,
// 0x826EFB58) store the table and call ~cGameObject. Size: RuffKing's five 4-byte RTPC members after cGameObject's
// 0x90 bytes, rounded to the class's 8-byte alignment; cAgencySquadChopper's m_nPoiCount follows it at 0x17E8.
#ifndef AUDIO_CEXHAUSTGAMEOBJECT_H
#define AUDIO_CEXHAUSTGAMEOBJECT_H

#include "Audio/cGameObject.h"

namespace Audio
{
    class cExhaustGameObject : public cGameObject
    {
    public:
        virtual ~cExhaustGameObject() {}
        // CD2 slot 5 (RuffKing's cGameObject name and slot): cAgencySquadChopper::Term calls it through the object's
        // vtable at this+0x1740 before tearing the vehicle down.
        virtual void Disable();

    private:
        unsigned char m_unmodelled90[0xA8 - 0x90];

        CD2_LAYOUT_CHECKS(cExhaustGameObject,
            CD2_SIZE(cExhaustGameObject, 0xA8))
    };
}

#endif // AUDIO_CEXHAUSTGAMEOBJECT_H
