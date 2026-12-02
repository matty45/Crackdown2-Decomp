#ifndef AI_cMissionCompletionZone_H
#define AI_cMissionCompletionZone_H

#include "rws/attributes.h"
#include "ZoneManager/cPlayerTriggerZone.h"

namespace AI
{
    class cMission;

    // RuffKing's base chain (cPlayerTriggerZone) gives the contained-players vector at +0x20; the registrar's
    // 0xF0 size matches these trailing fields.
    class cMissionCompletionZone : public ZoneManager::cPlayerTriggerZone
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // RuffKing name; CD2's TickUpdate (0x8245A0D0) expands it, including the empty-zone sentinel.
        unsigned int RetCompletionGameTime() const
        {
            if (RetNumContainedPlayers() != 0)
                return m_nEnteredTime + m_nCompletionDuration;
            return 0xFFFFFFFF;
        }
    private:
        cMission *m_pMission;                    // 0xE0
        unsigned int m_nCompletionDuration;      // 0xE4
        unsigned int m_nEnteredTime;             // 0xE8
        CD2_LAYOUT_CHECKS(cMissionCompletionZone,
            CD2_OFFSET(cMissionCompletionZone, m_pMission, 0xE0)
            CD2_OFFSET(cMissionCompletionZone, m_nCompletionDuration, 0xE4)
            CD2_OFFSET(cMissionCompletionZone, m_nEnteredTime, 0xE8)
            CD2_SIZE(cMissionCompletionZone, 0xF0))
    };
}

#endif
