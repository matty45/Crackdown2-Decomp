// GameManagement::cTagGameModePrototype and cTagGameMode: RuffKing's cTagGameMode.cpp, whose functions CD2 has in the
// same order of classes.
// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "GameManagement/cTagGameModePrototype.h"
#include "GameManagement/cTagGameMode.h"
#include "GameManagement/cTagParticipant.h"
#include "GameManagement/cGameModeSession.h"
#include "CHARACTER/cCharacter.h"
#include "PHYSICS/cDynamicPickup.h"
#include "PHYSICS/cPickupManager.h"
#include "PLAYER/cPlayer.h"
#include "UI/HUD/Components/EnvMarkers.h"
#include "UI/Map.h"
#include "cd2/memory.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/qlist.h"
#include "network/SNetGlobalData.h"

namespace GameManagement
{
    RWS::CAttributeHandler *cTagGameModePrototype::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cTagGameModePrototype;
    }

    const char *cTagGameModePrototype::RetClassName() const
    {
        return "cTagGameModePrototype";
    }

    int cTagGameModePrototype::RetStringID() const
    {
        return 0xB993343F;
    }

    static RWS::CClassFactory::CRegistrar cTagGameModePrototypeRegistrar(
        "cTagGameModePrototype", cTagGameModePrototype::MakeNew, 0x1d8, false);

    // CD2 0x828520F0.
    cGameMode *cTagGameModePrototype::CreateGameMode(cGameModeSession *pGameModeSession)
    {
        return new cTagGameMode(this, pGameModeSession);
    }

    // RuffKing's names. CD2 expands both in the functions below.
    inline void cTagGameMode::CreateOrb(const Fun_Runtime::Vec3 &vPos)
    {
        m_OrbID = PHYSICS::PICKUP::g_pPickupManager->AddNetAuthDynamicPickup(vPos, 5, RetGameModeSession()->RetHostID(), 0);
    }

    inline void cTagGameMode::DeleteOrb()
    {
        if (m_OrbID)
        {
            PHYSICS::PICKUP::g_pPickupManager->RemoveNetAuthDynamicPickup(m_OrbID);
            m_OrbID = 0;
            m_fOrbRespawnTimer = 0.0f;
        }
    }

    // CD2 0x828528C0.
    cTagGameMode::~cTagGameMode()

    {
        if (IsAuthority())
            DeleteOrb();
    }

    // CD2 0x82852958.
    void cTagGameMode::RemoveOrbCarrier(cTagParticipant *pTagParticipant, PLAYER::cPlayer *pPlayer)
    {
        unsigned char nParticipantID = pTagParticipant->RetParticipantID();
        m_lOrbCarriers.remove(nParticipantID);
        if (!Network::IsMigratingHost() && nParticipantID == m_nMigrationLastCarrierID)
            m_nMigrationLastCarrierID = 0xFF;
        if (pPlayer && pPlayer == PLAYER::cPlayer::RetLocalPlayer())
        {
            RemoveLocalPlayerEquipment();
            AddDefaultEquipment(pPlayer->RetCharacter());
        }
    }

    // CD2 0x82852A10.
    void cTagGameMode::TickUpdate(float dT)
    {
        cGameMode::TickUpdate(dT);
        if (RetGameModeSession()->IsGameInProgress() && m_OrbID && m_fOrbRespawnTimer > 0.0f)
        {
            m_fOrbRespawnTimer -= dT;
            if (m_fOrbRespawnTimer <= 0.0f)
            {
                m_fOrbRespawnTimer = 0.0f;
                if (IsAuthority())
                    RespawnOrb();
            }
        }
    }

    // CD2 0x82852AC0.
    void cTagGameMode::RespawnOrb()
    {
        PHYSICS::cDynamicPickup *pPickup = &m_OrbID->m_Data;
        Fun_Runtime::Mtx mXForm;
        RetGameModeSession()->GetRandPickupSpawnPoint(mXForm);
        PHYSICS::PICKUP::g_pPickupManager->ReRegisterPickup(pPickup, mXForm.GetPos());
        pPickup->SetPickupState(0);
    }

    // CD2 0x82852B90.
    void cTagGameMode::ForceDropOrb(CHARACTER::cCharacter *pCharacter)
    {
        if (pCharacter)
        {
            cTagParticipant *pParticipant =
                static_cast<cTagParticipant *>(RetGameModeSession()->RetParticipant(pCharacter));
            if (pParticipant && pParticipant->IsCarryingOrb())
            {
                if (IsAuthority())
                {
                    CHARACTER::cCharacter *pLocalCharacter = PLAYER::RetLocalPlayerCharacter();
                    pParticipant->SetCarryingOrb(false);
                    OnPickupDropped(pCharacter->RetPosition(), pCharacter == pLocalCharacter);
                }
                else if (pParticipant->RetParticipantID() == m_lOrbCarriers.back())
                {
                    m_nMigrationLastCarrierID = pParticipant->RetParticipantID();
                    m_vMigrationDropPosition = pCharacter->RetPosition();
                }
            }
        }
    }

    // CD2 0x82852C90.
    bool cTagGameMode::CanParticipantCollectPickup(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *,
                                                   bool) const
    {
        if (pPickup->RetPickupType() == 5 && !(IsAuthority() && m_OrbID && pPickup == &m_OrbID->m_Data))
            return false;
        return true;
    }

    // CD2 0x82852CD0.
    void cTagGameMode::OnPickupCollected(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                         bool bLocalPlayer)
    {
        cGameMode::OnPickupCollected(pPickup, pCharacter, bLocalPlayer);
        if (pPickup->RetPickupType() == 5)
        {
            if (bLocalPlayer)
                pCharacter->ActivatePowerUp(CHARACTER::PU_INVULNERABILITY, RetTagPrototype()->RetPickupInvulnTime_ms(), false);
            if (IsAuthority())
            {
                DeleteOrb();
                cTagParticipant *pParticipant =
                    static_cast<cTagParticipant *>(RetGameModeSession()->RetParticipant(pCharacter));
                pParticipant->SetCarryingOrb(true);
                pParticipant->SetOrbScoreDuration(RetTagPrototype()->RetCarryScoreDuration());
            }
        }
    }

    // CD2 0x82852DA0.
    void cTagGameMode::OnPickupDropped(const Fun_Runtime::Vec3 &vPos, bool)
    {
        CreateOrb(vPos);
        m_OrbID->m_Data.SetPickupState(1);
        m_fOrbRespawnTimer = RetTagPrototype()->RetOrbRespawnDuration();
        if (m_fOrbRespawnTimer == 0.0f)
            RespawnOrb();
    }

    // CD2 0x82853140.
    void cTagGameMode::OnPlayerLeave(CHARACTER::cCharacter *pCharacter, cGameModeParticipant *pParticipant)
    {
        cGameMode::OnPlayerLeave(pCharacter, pParticipant);
        if (pCharacter)
            ForceDropOrb(pCharacter);
    }

    // CD2 0x82853190.
    void cTagGameMode::OnBeginGame()
    {
        cPvPGameMode::OnBeginGame();
        if (IsAuthority())
        {
            Fun_Runtime::Mtx mXForm;
            RetGameModeSession()->GetRandPickupSpawnPoint(mXForm);
            CreateOrb(mXForm.GetPos());
            m_OrbID->m_Data.SetPickupState(0);
        }
        UI::Map::SetMarkersVisible(UI::Map::eMarkerType_Pickup, true);
        UI::Map::SetMarkersVisible(UI::Map::eMarkerType_LaunchPad, true);
        UI::HUD::EnvMarkers::AddRTagOrbMarker(this);
    }

    // CD2 0x82853278.
    void cTagGameMode::OnEndGame()
    {
        cPvPGameMode::OnEndGame();
        if (IsAuthority())
            DeleteOrb();
        UI::Map::SetMarkersVisible(UI::Map::eMarkerType_Pickup, false);
        UI::Map::SetMarkersVisible(UI::Map::eMarkerType_LaunchPad, false);
        UI::HUD::EnvMarkers::RemoveRTagOrbMarker(this);
        m_lOrbCarriers.clear();
    }

    // CD2 0x82853310.
    void cTagGameMode::MigrateHost(unsigned char nHostID, unsigned char nOldHost)
    {
        cGameMode::MigrateHost(nHostID, nOldHost);
        if (nHostID == Network::RetLocalNodeID())
        {
            if (m_OrbID)
            {
                m_OrbID->m_Data.MakeAuthority();
                switch (m_OrbID->m_Data.RetPickupState())
                {
                case 0:
                    m_fOrbRespawnTimer = 0.0f;
                    break;
                case 1:
                    if (m_fOrbRespawnTimer <= 0.0f)
                        RespawnOrb();
                    break;
                }
            }
            if (m_nMigrationLastCarrierID != 0xFF)
            {
                m_lOrbCarriers.remove(m_nMigrationLastCarrierID);
                cTagParticipant *pParticipant =
                    static_cast<cTagParticipant *>(RetGameModeSession()->RetParticipant(m_nMigrationLastCarrierID));
                if (pParticipant)
                    pParticipant->SetCarryingOrb(false);
            }
            if (m_lOrbCarriers.empty())
            {
                if (!m_OrbID)
                {
                    if (m_nMigrationLastCarrierID != 0xFF)
                    {
                        OnPickupDropped(m_vMigrationDropPosition, false);
                    }
                    else
                    {
                        Fun_Runtime::Mtx mXForm;
                        RetGameModeSession()->GetRandPickupSpawnPoint(mXForm);
                        CreateOrb(mXForm.GetPos());
                        m_OrbID->m_Data.SetPickupState(0);
                    }
                }
                m_OrbID->m_Data.SetActive(true);
            }
            else
            {
                DeleteOrb();
                unsigned char nCarrierID = m_lOrbCarriers.back();
                tOrbCarrierID lOrbCarriers(m_lOrbCarriers);
                for (tOrbCarrierID::iterator it = lOrbCarriers.begin(); it != lOrbCarriers.end(); ++it)
                {
                    cTagParticipant *pParticipant =
                        static_cast<cTagParticipant *>(RetGameModeSession()->RetParticipant(*it));
                    if (*it != nCarrierID)
                        pParticipant->SetCarryingOrb(false);
                }
            }
        }
        else if (m_OrbID && m_OrbID->m_Data.RetNodeID() == nOldHost)
        {
            PHYSICS::PICKUP::g_pPickupManager->RemoveDynamicPickupFromWorld(m_OrbID->m_Data.RetNode());
            m_OrbID = 0;
        }
        m_nMigrationLastCarrierID = 0xFF;
        m_vMigrationDropPosition.Zero();
    }

    // CD2 0x82853678.
    void cTagGameMode::AttachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                             unsigned int nIndex)
    {
        cGameMode::AttachSimulatedPickup(pID, nTypeID, nIndex);
        if (nTypeID == 5)
            m_OrbID = pID;
    }

    // CD2 0x828536A8.
    void cTagGameMode::DetachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                             unsigned int nIndex)
    {
        cGameMode::DetachSimulatedPickup(pID, nTypeID, nIndex);
        if (nTypeID == 5)
            m_OrbID = 0;
    }

    // CD2 0x828536F0.
    void cTagGameMode::OnPickupStateChanged(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned char)
    {
        if (pID == m_OrbID)
        {
            switch (pID->m_Data.RetPickupState())
            {
            case 0:
                m_fOrbRespawnTimer = 0.0f;
                break;
            case 1:
                m_fOrbRespawnTimer = RetTagPrototype()->RetOrbRespawnDuration();
                break;
            }
        }
    }

    // CD2 0x82853978.
    cGameModeSpawnPoint *cTagGameMode::GetPlayerSpawnPoint(Fun_Runtime::Mtx &mXForm, PLAYER::cPlayer *pPlayer) const
    {
        return RetGameModeSession()->GetDistanceRankedSpawnPoint(mXForm, pPlayer, RetOrbPosition());
    }
}
