// GameManagement/cDeathMatchParticipant.cpp: RuffKing's Libraries/Shared/GameManagement/cDeathMatchParticipant.cpp.
// Its text range and the evidence for it are in config/splits.txt. IsVisibleToLocalParticipant (0x82851690) and
// ReplicateFields (0x82851798) are matched; the remaining functions stay open.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GameManagement/cDeathMatchParticipant.h"
#include "rws/time.h"

namespace GameManagement
{
    bool cDeathMatchParticipant::IsVisibleToLocalParticipant(cGameModeParticipant *pLocalParticipant) const
    {
        bool bVisible = static_cast<unsigned int>(RWS::Time::RetGameTimeSecs() * 1000.0f) < m_nPingTimeEnd
                        || cGameModeParticipant::IsVisibleToLocalParticipant(pLocalParticipant);
        return bVisible;
    }

    void cDeathMatchParticipant::ReplicateFields()
    {
        cGameModeParticipant::ReplicateFields();

        int points = m_nPoints;
        unsigned int kills = m_nKills;
        unsigned int deaths = m_nDeaths;
        unsigned int suicides = m_nSuicides;

        bool bPoints = ReplicateInt(&points, eDMP_Points);
        bool bKills = ReplicateUInt32(&kills, eDMP_Kills);
        bool bDeaths = ReplicateUInt32(&deaths, eDMP_Deaths);
        bool bSuicides = ReplicateUInt32(&suicides, eDMP_Suicides);

        // 0xC7 is the read mode the replication helpers themselves test at m_iReadWrite; apply what was read.
        if (m_iReadWrite == 0xC7)
        {
            if (bPoints)
                SetNumPoints(points);
            if (bKills)
                m_nKills = kills;
            if (bDeaths)
                m_nDeaths = deaths;
            if (bSuicides)
                m_nSuicides = suicides;
        }
    }
}
