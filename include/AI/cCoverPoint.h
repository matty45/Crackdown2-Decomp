// AI::cCoverPoint (Crackdown 2): STAND-IN; class, members and functions from RuffKing (AI/Markup/cCoverPoint.h), only
// what is needed so far. CD2's MakeNew (0x823FD2A0) allocates 0x40 bytes (as its registrar 0x82F614D0 says), installs the
// three-slot table 0x820FC1B8, clears the position at +0x10 and stores gang 6 at +0x30 and the valid bit (0x04) at +0x31;
// HandleAttributes (0x823FD370) stores the matrix's position at +0x10 and its rotation at +0x20, and inserts the type
// (0xC0), the angle (0x30) and the validity in the byte at +0x31.
#ifndef AI_CCOVERPOINT_H
#define AI_CCOVERPOINT_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/quat.h"
#include "fun_runtime/vec3.h"
#include "rws/attributes.h"

namespace Prop { class cProp; }

namespace AI
{
    class cCoverPoint
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's; CD2 0x82393D48 (cProp's net-role overrides, 0x827296A0, pass false).
        static void SetPropCoverValidity(Prop::cProp *const pProp, bool const bValidity);

        virtual const Fun_Runtime::cClass &RetClass() const;     // 0: 0x823FCD38
        virtual bool IsA(const Fun_Runtime::cClass &) const;     // 1: 0x823FCD48
        virtual ~cCoverPoint();                                  // 2: 0x823FD328

        // RuffKing's body; CD2 expands it in cCoverAgent::ActivateAgent (0x823F3B58).
        bool Unlock()
        {
            if (!m_bLocked)
                return false;
            m_bLocked = false;
            m_nLockedByGang = 6;
            return true;
        }

    private:
        Fun_Runtime::Vec3 m_Pos;             // 0x10
        Fun_Runtime::Quat m_Rot;             // 0x20
        unsigned char m_nLockedByGang;       // 0x30
        unsigned char m_nType : 2;           // 0x31
        unsigned char m_nAngle : 2;
        unsigned char m_bLocked : 1;
        unsigned char m_bValid : 1;

        CD2_LAYOUT_CHECKS(cCoverPoint,
            CD2_SIZE(cCoverPoint, 0x40)
            CD2_OFFSET(cCoverPoint, m_Pos, 0x10)
            CD2_OFFSET(cCoverPoint, m_Rot, 0x20)
            CD2_OFFSET(cCoverPoint, m_nLockedByGang, 0x30))
    };
}

#endif // AI_CCOVERPOINT_H
