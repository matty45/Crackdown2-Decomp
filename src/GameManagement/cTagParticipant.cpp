// GameManagement/cTagParticipant.cpp: RuffKing's Libraries/Shared/GameManagement/cTagParticipant.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GameManagement/cTagParticipant.h"
#include "GameManagement/cGameMode.h"
#include "GameManagement/cTagGameModePrototype.h"
#include "CHARACTER/cAgentTintProfile.h"

namespace GameManagement
{
    void cTagParticipant::OnEndGame()
    {
        if (m_bCarryingOrb)
        {
            DestroyOrbVFX();
            m_bCarryingOrb = false;
        }
        cGameModeParticipant::OnEndGame();
    }

    unsigned int cTagParticipant::RetParticipantColour() const
    {
        if (m_bCarryingOrb)
            return static_cast<cTagGameModePrototype *>(RetGameMode()->m_pPrototype)->RetOrbCarrierMMColour();
        return cGameModeParticipant::RetParticipantColour();
    }

    bool cTagParticipant::IsVisibleToLocalParticipant(cGameModeParticipant *pLocalParticipant) const
    {
        if (m_bCarryingOrb)
            return true;
        if (pLocalParticipant && static_cast<const cTagParticipant *>(pLocalParticipant)->m_bCarryingOrb)
            return true;
        return cGameModeParticipant::IsVisibleToLocalParticipant(pLocalParticipant);
    }

    _XMCOLOR cTagParticipant::CalcTintColour()
    {
        if (m_bCarryingOrb)
            return CHARACTER::cAgentTintProfile::RetTintColour(CHARACTER::AT_ORB_CARRIER);
        return cGameModeParticipant::CalcTintColour();
    }
}
