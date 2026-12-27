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
#include "CHARACTER/cCharacter.h"
#include "GameManagement/cTagGameMode.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cParticleEffectManager.h"

namespace GameManagement
{
    cTagParticipant::~cTagParticipant()
    {
    }

    void cTagParticipant::Term()
    {
        cGameModeParticipant::Term();
        if (m_bCarryingOrb)
        {
            m_bCarryingOrb = false;
            CHARACTER::cCharacter *pCharacter = RetCharacter();
            PLAYER::cPlayer *pPlayer = pCharacter ? pCharacter->RetPlayer() : 0;
            static_cast<cTagGameMode *>(RetGameMode())->RemoveOrbCarrier(this, pPlayer);
        }
        DestroyOrbVFX();
    }

    void cTagParticipant::DestroyOrbVFX()
    {
        CHARACTER::cCharacter *pCharacter = RetCharacter();
        if (pCharacter)
        {
            pCharacter->TerminateEffect(&m_pOrbTrailCarrierVFX);
            pCharacter->TerminateEffect(&m_pOrbCarrierVFX);
        }
        if (m_pOrbCarrierVFX)
        {
            m_pOrbCarrierVFX->StopEmitters();
            m_pOrbCarrierVFX->SetAsOrphan();
            VFX::g_pParticleEffectManager->TerminateParticleEffect(m_pOrbCarrierVFX);
            m_pOrbCarrierVFX->Release();
            m_pOrbCarrierVFX = 0;
        }
        if (m_pOrbTrailCarrierVFX)
        {
            m_pOrbTrailCarrierVFX->StopEmitters();
            m_pOrbTrailCarrierVFX->SetAsOrphan();
            VFX::g_pParticleEffectManager->TerminateParticleEffect(m_pOrbTrailCarrierVFX);
            m_pOrbTrailCarrierVFX->Release();
            m_pOrbTrailCarrierVFX = 0;
        }
        m_WwiseGameObject.Update(false, Fun_Runtime::ZeroVec, 0, false, true);
    }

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
            return static_cast<cTagGameModePrototype *>(RetGameMode()->RetPrototype())->RetOrbCarrierMMColour();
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
