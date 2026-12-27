// unknown::cRenegadesProfile: an arena's set-up for the Renegades game mode. Not in RuffKing; the layout is CD2's:
// MakeNew (0x8287ADF0, the constructor expanded in it) sets the defaults and HandleAttributes (0x8287AFB8) reads the
// eleven commands in the members' order. The member names are ours, after the game mode's use of them: it looks a profile
// up by its arena (0x82878348) and gives each team's convoy the patrol route, the team's first and last node (0x82873948;
// -1 divides the route evenly), the time to travel it (0x828748C0 divides the route's length by it) and the radius.
#ifndef unknown_cRenegadesProfile_H
#define unknown_cRenegadesProfile_H

#include "cd2/layout.h"
#include "rws/attributes.h"

namespace AI { class cPatrolRoute; }
namespace GameManagement { class cGameModeArena; }

namespace unknown
{
    class cRenegadesProfile : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        cRenegadesProfile();
        virtual ~cRenegadesProfile();
        virtual void HandleAttributes(const RWS::CAttributePacket &packet);
        virtual const char *RetClassName() const;

    private:
        enum { NUM_TEAMS = 2 };

        GameManagement::cGameModeArena *m_pArena;       // 0x18
        const AI::cPatrolRoute *m_pPatrolRoute;         // 0x1C
        int m_nStartNode[NUM_TEAMS];                    // 0x20
        int m_nEndNode[NUM_TEAMS];                      // 0x28
        float m_fTravelTime;                            // 0x30
        float m_fDefaultSpeed;                          // 0x34
        bool m_b38;                                     // 0x38
        bool m_b39;                                     // 0x39
        float m_fRadius;                                // 0x3C

        CD2_LAYOUT_CHECKS(cRenegadesProfile,
            CD2_SIZE(cRenegadesProfile, 0x40)
            CD2_OFFSET(cRenegadesProfile, m_pArena, 0x18)
            CD2_OFFSET(cRenegadesProfile, m_nEndNode, 0x28)
            CD2_OFFSET(cRenegadesProfile, m_fTravelTime, 0x30)
            CD2_OFFSET(cRenegadesProfile, m_b39, 0x39)
            CD2_OFFSET(cRenegadesProfile, m_fRadius, 0x3C))
    };
}

#endif
