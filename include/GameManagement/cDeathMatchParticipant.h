// STAND-IN: GameManagement::cDeathMatchParticipant. Base and the four score fields are from the RuffKing PDB
// (cGameModeParticipant at +0, m_nPoints at +0x250, then m_nKills/m_nDeaths/m_nSuicides; size 0x260, which CD2's
// factory allocation (0x82851890, li r3,0x260) confirms). The virtual slots are CD2's primary table 0x8215C1A8:
// IsVisibleToLocalParticipant (24) and ReplicateFields (9) are matched; SetNumPoints (48, this class's one new slot)
// is declared for ReplicateFields' table call but its body is still open. Fields between are not claimed.
#ifndef GAMEMANAGEMENT_CDEATHMATCHPARTICIPANT_H
#define GAMEMANAGEMENT_CDEATHMATCHPARTICIPANT_H

#include "GameManagement/cGameModeParticipant.h"

namespace GameManagement
{
    class cDeathMatchParticipant : public cGameModeParticipant
    {
    public:
        enum eReplicatedDMPFields
        {
            eDMP_Points = 1,
            eDMP_Kills = 2,
            eDMP_Deaths = 3,
            eDMP_Suicides = 4,
        };
        // CD2 0x82851690: primary virtual slot 24; returns true while the HUD ping is still active, else asks the base.
        virtual bool IsVisibleToLocalParticipant(cGameModeParticipant *pLocalParticipant) const;
        // CD2 0x82851798: cReplicatedClass slot 9.
        virtual void ReplicateFields();
        // CD2 0x82851710: this class's new primary virtual, slot 48 (after the base's empty slot 47). Body not
        // written yet; ReplicateFields calls it through the table at 0xC0.
        virtual unsigned int SetNumPoints(int nPoints);

    protected:
        int m_nPoints;                  // 0x250
        unsigned int m_nKills;          // 0x254
        unsigned int m_nDeaths;         // 0x258
        unsigned int m_nSuicides;       // 0x25C

        CD2_LAYOUT_CHECKS(cDeathMatchParticipant,
            CD2_SIZE(cDeathMatchParticipant, 0x260)
            CD2_OFFSET(cDeathMatchParticipant, m_nPoints, 0x250)
            CD2_OFFSET(cDeathMatchParticipant, m_nKills, 0x254)
            CD2_OFFSET(cDeathMatchParticipant, m_nDeaths, 0x258)
            CD2_OFFSET(cDeathMatchParticipant, m_nSuicides, 0x25C))
    };
}

#endif // GAMEMANAGEMENT_CDEATHMATCHPARTICIPANT_H
