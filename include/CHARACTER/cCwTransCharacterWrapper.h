#include "gom/object_prototype.h"
// CHARACTER::cCwTransCharacterWrapper: the player's character class in Crackdown 2 (CD2 only; Burn renamed it
// cPlayerCharacterWrapper: Burn's CHARACTER::EmitTransCharacterClassSizeBreakDown, in cPlayerCharacterWrapper.cpp,
// prints the "Trans Character" sizes). STAND-IN, sized to CD2; only what matched code needs so far. Evidence (CD2):
//   - StaticCreateClass 0x8253EE20 builds cClass(0x672, "cCwTransCharacterWrapper", 0x5B40); the initializer 0x82FAC110
//     stores its result in the class pointer 0x83823D4C, which RetClass (0x8253ECF8) and IsA (0x8253ED08) read.
//   - Base: its constructor 0x82267148 (SpawnFromPrototype 0x8253EDE8 tail-calls it) first calls cCwTransCharacter's
//     constructor 0x82231358 (CHARACTER/cCwTransCharacter.h).
//   - m_Targeting (0x2E00): a TGT::cPlayerTargeting, built by 0x827790F0(member, this) and stored in m_pTargeting by
//     the constructor; RuffKing's cFrontEndAgent and Burn's cPlayerCharacterWrapper have TGT::cPlayerTargeting
//     m_Targeting.
//   - m_AiTargeting (0x35C0; the name is ours): a TGT::cAiTargeting (vptr 0x82147B98, owner at +4).
//   - SetAITargeting is ours: PLAYER::cPlayer::SetAITargeting (0x82724998) writes m_pTargeting directly, which the
//     original could only do through an inline accessor (m_pTargeting is protected in RuffKing).
#ifndef CHARACTER_CCWTRANSCHARACTERWRAPPER_H
#define CHARACTER_CCWTRANSCHARACTERWRAPPER_H

#include "fun_runtime/class.h"
#include "CHARACTER/cCwTransCharacter.h"
#include "TGT/cPlayerTargeting.h"
#include "TGT/cAiTargeting.h"

namespace CHARACTER
{
    class cCwTransCharacterWrapper : public cCwTransCharacter
    {
    private:
        TGT::cPlayerTargeting m_Targeting;      // 0x2E00
        TGT::cAiTargeting m_AiTargeting;        // 0x35C0
        unsigned char m_pad3620[0x5B40 - 0x3620];

    public:
        // CD2 0x8253EDD8: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x8253ECF8 / 0x8253ED08: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 spawning initializer 0x82FAC1F0 names placement factory 0x8253ede8.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x82267148: the placement factory (0x8253EDE8) calls it out of line with the prototype.
        cCwTransCharacterWrapper(GOM::cObjectPrototype *);
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcCwTransCharacterWrapperClass;     // 0x83823D4C

        void SetAITargeting(bool bAITargeting)
        {
            if (bAITargeting)
                m_pTargeting = &m_AiTargeting;
            else
                m_pTargeting = &m_Targeting;
        }

        // CD2 0x8253EEB8 is this class's deleting destructor; declaring it emits the vtable and
        // the twelve secondary-base adjustor thunks this object defines.
        virtual ~cCwTransCharacterWrapper();
        // CD2's table (0x82019300) holds 0x8253EE08 at slot 443, where cCwTransCharacter's (0x82018BE8) holds the empty
        // 0x82580578; the slot's name is cCharacter's placeholder.
        virtual void vf443();

        CD2_LAYOUT_CHECKS(cCwTransCharacterWrapper,
            CD2_SIZE(cCwTransCharacterWrapper, 0x5B40)
            CD2_OFFSET(cCwTransCharacterWrapper, m_Targeting, 0x2E00)
            CD2_OFFSET(cCwTransCharacterWrapper, m_AiTargeting, 0x35C0))
    };
}

#endif // CHARACTER_CCWTRANSCHARACTERWRAPPER_H
