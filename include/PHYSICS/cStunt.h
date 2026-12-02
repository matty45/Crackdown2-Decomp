// PHYSICS::cStunt: STAND-IN, reference base order; CD2 factory/descriptor give size 0xEC.
// CD2's destructor (0x82712AC8) destroys the name string at 0xC4 and the ring vector at 0x84, and both offsets are
// RuffKing's 0x30 lower (RuffKing's own fields start at 0xAD), so the reference layout is used shifted by -0x30.
#ifndef PHYSICS_CSTUNT_H
#define PHYSICS_CSTUNT_H

#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "gom/non_game_base.h"
#include "rws/systemcommands.h"
#include "fun_runtime/vector.h"
#include "fun_runtime/string.h"

namespace PHYSICS
{
    class cStuntRing;

    class cStunt : public RWS::CSystemCommands, public cNonGameBase
    {
    public:
        virtual ~cStunt();
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // CD2's table 0x82009478 overrides these inherited slots: HandleAttributes (1), Term (6), HandleEvents.
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual Fun_Runtime::RetVal Term();
        virtual void HandleEvents(RWS::CMsg &);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcStuntClass;
    private:
        // CD2 leaves 0x7C..0x80 alone; RuffKing's fields, shifted to CD2's offsets.
        unsigned char m_unmodelled7C[0x7D - 0x7C];
        bool m_bIsAvailable;                                                     // RuffKing 0xAD
        unsigned char m_unmodelled7E[0x80 - 0x7E];
        int m_nID;                                                               // RuffKing 0xB0
        Fun_Runtime::cVector<cStuntRing *> m_vRingVec;                           // RuffKing 0xB4
        float m_fHorizViewDistance;                                              // RuffKing 0xC4
        float m_fVertViewDistance;                                               // RuffKing 0xC8
        float m_fActiveHorizViewDistance;                                        // RuffKing 0xCC
        float m_fActiveVertViewDistance;                                         // RuffKing 0xD0
        bool m_bActive;                                                          // RuffKing 0xD4
        float m_fActiveTimer;                                                    // RuffKing 0xD8
        float m_fSwitchOffTime;                                                  // RuffKing 0xDC
        int m_nStuntEffectID;                                                    // RuffKing 0xE0
        int m_nStuntWaitingEffectID;                                             // RuffKing 0xE4
        int m_nStuntPassThroughEffectID;                                         // RuffKing 0xE8
        float m_fRingFadeTime;                                                   // RuffKing 0xEC
        unsigned char m_nCurrentActiveRing;                                      // RuffKing 0xF0
        unsigned char m_nNBNextRings;                                            // RuffKing 0xF1
        Fun_Runtime::cString m_Name;                                             // RuffKing 0xF4
        unsigned int m_nSkillPts;                                                // RuffKing 0x110
        int m_eStuntType;                                                        // RuffKing 0x114
        int m_eStuntVehicleType;                                                 // RuffKing 0x118
        CD2_LAYOUT_CHECKS(cStunt,
            CD2_SIZE(cStunt, 0xEC)
            CD2_OFFSET(cStunt, m_bIsAvailable, 0x7D)
            CD2_OFFSET(cStunt, m_nID, 0x80)
            CD2_OFFSET(cStunt, m_vRingVec, 0x84)
            CD2_OFFSET(cStunt, m_Name, 0xC4))
    };
}

#endif // PHYSICS_CSTUNT_H
