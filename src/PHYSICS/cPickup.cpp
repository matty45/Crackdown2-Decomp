// PHYSICS/cPickup.cpp: RuffKing's Libraries/Shared/Physics/cPickup.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "PHYSICS/cPickupBase.h"
#include "PHYSICS/cPickup.h"
#include "cd2/memory.h"
#include "PHYSICS/cDynamicPickup.h"
#include "PHYSICS/cPickupManager.h"
#include "PHYSICS/cPickupProfile.h"
#include "GameManagement/cGameModeManager.h"
#include "PLAYER/cPlayer.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cVFXPriorityTable.h"
#include "fun_runtime/maths.h"
#include "fun_runtime/mtx.h"
#include "network/NetObjectID.h"
#include "network/SNetGlobalData.h"
#include "rws/msg.h"
#include "rws/time.h"
#include "unknown/cVirtualCamera.h"

namespace PHYSICS
{
    // CD2 initializer 0x82FF0698 stores the descriptor used by RetClass at 0x83849530.
    const Fun_Runtime::cClass *cPickup::ms_pcPickupClass = &cPickup::StaticCreateClass();

    RWS::CAttributeHandler *cPickupBase::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cPickupBase;
    }

    const char *cPickupBase::RetClassName() const
    {
        return "cPickupBase";
    }

    Fun_Runtime::Vec3 cPickupBase::RetScriptPosition() const
    {
        return Fun_Runtime::Vec3(m_Position.x, m_Position.y, m_Position.z);
    }

    const Fun_Runtime::cClass &cPickup::RetClass() const
    {
        return *ms_pcPickupClass;
    }

    bool cPickup::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPickupClass->IsA(c);
    }

    const char *cPickup::RetClassName() const
    {
        return "cPickup";
    }

    const Fun_Runtime::cClass &cDynamicPickup::RetClass() const
    {
        return *ms_pcDynamicPickupClass;
    }

    bool cDynamicPickup::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcDynamicPickupClass->IsA(c);
    }

    bool cDynamicPickup::CanPickupNow()
    {
        return m_fCantPickupTimer <= 0.0f;
    }

    bool cDynamicPickup::IsOwnedLocally()
    {
        return m_eNetRole == eNR_Authority;
    }

    void cDynamicPickup::CalculateLOD(int nNodeID)
    {
        m_LOD[nNodeID] = 0;
    }

    Fun_Runtime::cClass &cPickupBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *pickupBaseClass = new Fun_Runtime::cClass(0x113, "cPickupBase", 0x150);
        return *pickupBaseClass;
    }

    // CD2 0x827093D8.
    cPickupBase::cPickupBase()
    {
        m_pNextPickup = 0;
        m_ePickupType = -1;
        m_ePickupArea = eArea_Invalid;
        m_bIsActive = true;
        m_Position = Fun_Runtime::Vec3();
        m_fFadeTimer = 0.0f;
        m_pPickUpVFX = 0;
        m_bDrawPickup = false;
        m_bPickupAudible = false;
        m_bForceFadeIn = false;
        m_nID = -1;
    }

    // CD2 0x82709510.
    void cPickupBase::ReInit()
    {
        TERMINATE_PARTICLE_EFFECT(m_pPickUpVFX);
        m_pNextPickup = 0;
        m_ePickupType = -1;
        m_ePickupArea = eArea_Invalid;
        m_bIsActive = true;
        m_Position = Fun_Runtime::Vec3();
        m_pPickUpVFX = 0;
        m_fFadeTimer = 0.0f;
        m_bDrawPickup = false;
        m_bPickupAudible = false;
        m_bForceFadeIn = false;
        m_nID = -1;
    }

    cPickupBase::~cPickupBase()
    {
    }

    // CD2 0x827096B8.
    Fun_Runtime::RetVal cPickupBase::Term()
    {
        UnLinkMsg(RWS::iMsgRunningTick);
        TERMINATE_PARTICLE_EFFECT(m_pPickUpVFX);
        m_WwiseGameObject.Update(false, Fun_Runtime::ZeroVec, 0, false, false);
        cNonGameBase::Term();
        return Ret_OK;
    }

    // CD2 0x827097D8.
    Fun_Runtime::RetVal cPickupBase::Init(const RWS::CAttributePacket &attr)
    {
        cNonGameBase::Init(attr);
        for (RWS::CAttributeCommandIterator it(attr, RWS::CSystemCommands::pCSystemCommandsClassID); !it.IsFinished(); ++it)
        {
            if (it->GetCommandId() == CMD_LoadMatrix)
                m_Position = it->GetAs_Mtx().GetPos();
        }
        for (RWS::CAttributeCommandIterator it(attr, "cPickupBase"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
                m_ePickupArea = static_cast<eArea>(rwSwap32(it->GetAs_UInt32()));
                break;
            }
        }
        if (attr.IsInstanceCreationPacket())
            m_nID = PICKUP::g_pPickupManager->RegisterPickup(this);
        return Ret_OK;
    }

    // CD2 0x82709930.
    void cPickupBase::HandleEvents(RWS::CMsg &)
    {
        if (m_bDrawPickup)
        {
            if (!m_pPickUpVFX)
            {
                int nEffectId = -1;
                float fPri = 0.0f;
                float fScale = 1.0f;
                GetVFXData(nEffectId, fPri, fScale);
                Fun_Runtime::Mtx matrix;
                matrix.ScaleSet(fScale);
                matrix.SetPos(m_Position);
                VFX::cParticleEffectManager::SpawnParticleEffect(nEffectId, &matrix, 0, &m_pPickUpVFX, fPri);
                Fun_Runtime::Vec3 vCameraPos;
                if (PLAYER::cPlayer::g_pLocalPlayer)
                {
                    const Fun_Runtime::Mtx *pCameraMatrix = PLAYER::cPlayer::g_pLocalPlayer->RetVirtualCamera()->RetCameraMatrix();
                    if (pCameraMatrix)
                    {
                        vCameraPos = pCameraMatrix->GetPos();
                        vCameraPos.y = 0.0f;
                    }
                }
                if (!m_bForceFadeIn)
                {
                    Fun_Runtime::Vec3 vPickupPos;
                    vPickupPos.x = m_Position.x;
                    vPickupPos.z = m_Position.z;
                    if (Fun_Runtime::LengthSq(vCameraPos - vPickupPos) < 10000.0f)
                        m_fFadeTimer = 1.0f;
                }
            }
            if (m_pPickUpVFX)
            {
                m_fFadeTimer += RWS::Time::RetDeltaTimeSecs();
                if (m_fFadeTimer > 1.0f)
                {
                    m_pPickUpVFX->SetAllAlpha(1.0f, true);
                    m_bForceFadeIn = false;
                    m_fFadeTimer = 1.0f;
                }
                else
                {
                    m_pPickUpVFX->SetAllAlpha(Fun_Runtime::Clamp<float>(m_fFadeTimer, 0.0f, 1.0f), true);
                }
            }
        }
        else
        {
            m_bForceFadeIn = false;
            if (m_pPickUpVFX)
            {
                if (m_ePickupType == 5)
                    m_fFadeTimer -= RWS::Time::RetDeltaTimeSecs() * 5.0f;
                else
                    m_fFadeTimer -= RWS::Time::RetDeltaTimeSecs();
                if (m_fFadeTimer < 0.0f)
                {
                    m_pPickUpVFX->SetAllAlpha(0.0f, true);
                    if (m_pPickUpVFX)
                        TERMINATE_PARTICLE_EFFECT(m_pPickUpVFX);
                    m_fFadeTimer = 0.0f;
                }
                else
                {
                    m_pPickUpVFX->SetAllAlpha(Fun_Runtime::Clamp<float>(m_fFadeTimer, 0.0f, 1.0f), true);
                }
            }
            else if (!m_bPickupAudible)
            {
                UnLinkMsg(RWS::iMsgRunningTick);
            }
        }
        m_WwiseGameObject.Update(m_bPickupAudible, reinterpret_cast<const Fun_Runtime::OldVec3 &>(m_Position), m_ePickupType,
            false, false);
        m_bPickupAudible = false;
        m_bDrawPickup = false;
    }

    // CD2 0x82709D18.
    void cPickupBase::SetActive(bool bActive)
    {
        if (m_bIsActive && !bActive)
        {
            switch (m_ePickupType)
            {
            case 0:
            case 1:
            case 2:
            case 3:
            {
                Fun_Runtime::Mtx matrix;
                matrix.SetPos(m_Position);
                VFX::cParticleEffectManager::SpawnParticleEffect(cPickupProfile::RetEffectID(ePU_AgilityMarkerFade), &matrix, 0,
                    0, VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_CheckpointPassThrough));
                PICKUP::g_pPickupManager->AddAgilityPickup(m_ePickupArea);
                break;
            }
            case 4:
                PICKUP::g_pPickupManager->AddHiddenPickup(m_ePickupArea);
                break;
            case 11:
            {
                Fun_Runtime::Mtx matrix;
                matrix.SetPos(m_Position);
                VFX::cParticleEffectManager::SpawnParticleEffect(cPickupProfile::RetEffectID(ePU_AgilityMarkerFade), &matrix, 0,
                    0, VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_CheckpointPassThrough));
                break;
            }
            }
        }
        m_bIsActive = bActive;
    }

    // CD2 0x82709EC8.
    bool cPickupBase::GetActive() const
    {
        switch (m_ePickupType)
        {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 9:
        case 10:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
            if (!GameManagement::RetGameModeManager()->RetCampaignGameMode())
                return IsA(*cDynamicPickup::ms_pcDynamicPickupClass);
            break;
        }
        return m_bIsActive;
    }

    // CD2 0x82709FC0.
    void cPickupBase::GetVFXData(int &nEffectId, float &fPri, float &fScale)
    {
        switch (m_ePickupType)
        {
        case 4:
            nEffectId = cPickupProfile::RetEffectID(ePU_HiddenPackage);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_AgencyPickup);
            break;
        case 5:
            if (GameManagement::cGameModeManager::RetCurrentGameModeType() == GameManagement::eGM_VehicleTag)
                nEffectId = cPickupProfile::RetEffectID(26);
            else
                nEffectId = cPickupProfile::RetEffectID(ePU_RocketTagOrb);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_TagOrb);
            break;
        case 6:
            nEffectId = cPickupProfile::RetEffectID(ePU_InvisibilityPU);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetPowerupVFXScale();
            break;
        case 7:
            nEffectId = cPickupProfile::RetEffectID(ePU_InvulnerabilityPU);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetPowerupVFXScale();
            break;
        case 8:
            nEffectId = cPickupProfile::RetEffectID(ePU_QuadDamagePU);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetPowerupVFXScale();
            break;
        case 11:
            nEffectId = cPickupProfile::RetEffectID(ePU_AgilityMarker1);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_AgilityPickup);
            break;
        case 12:
            nEffectId = cPickupProfile::RetEffectID(14);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 13:
            nEffectId = cPickupProfile::RetEffectID(15);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 14:
            nEffectId = cPickupProfile::RetEffectID(16);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 15:
            nEffectId = cPickupProfile::RetEffectID(17);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 16:
            nEffectId = cPickupProfile::RetEffectID(18);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 17:
            nEffectId = cPickupProfile::RetEffectID(19);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 18:
            nEffectId = cPickupProfile::RetEffectID(20);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 19:
            nEffectId = cPickupProfile::RetEffectID(21);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 20:
            nEffectId = cPickupProfile::RetEffectID(22);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 21:
            nEffectId = cPickupProfile::RetEffectID(23);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            fScale = cPickupProfile::RetExtraPowerupVFXScale();
            break;
        case 22:
            nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXPU023_RenegadesFlag1");
            fPri = 100.0f;
            break;
        case 23:
            nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXPU023_RenegadesFlag2");
            fPri = 100.0f;
            break;
        case 24:
            nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXPU023_RenegadesFlag3");
            fPri = 100.0f;
            break;
        case 25:
            nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXPU023_RenegadesFlag4");
            fPri = 100.0f;
            break;
        case 26:
            nEffectId = cPickupProfile::RetEffectID(24);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            break;
        case 27:
            nEffectId = cPickupProfile::RetEffectID(25);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_Powerup);
            break;
        default:
            nEffectId = cPickupProfile::RetEffectID(m_ePickupType);
            fPri = VFX::cVFXPriorityTable::RetPriority(VFX::eVFXType_AgilityPickup);
            break;
        }
    }

    // CD2 0x8270A460 (RuffKing's shape: store the position, then move the pickup's effect to it).
    void cPickupBase::SetPosition(Fun_Runtime::Vec3 const &Pos)
    {
        m_Position = Pos;
        VFX::cParticleEffectInstance *pVFX = m_pPickUpVFX;
        if (pVFX)
        {
            Fun_Runtime::Mtx mat(pVFX->GetMatrix());
            mat.SetPos(m_Position);
            pVFX->SetMatrix(&mat);
        }
    }

    // CD2 0x8270A570: cPickupBase is constructed out of line and the compiler then installs cPickup's tables.
    cPickup::cPickup()
    {
    }

    Fun_Runtime::cClass &cPickup::StaticCreateClass()
    {
        static Fun_Runtime::cClass *pickupClass = new Fun_Runtime::cClass(0x114, "cPickup", 0x150);
        return *pickupClass;
    }

    Fun_Runtime::cClass &cDynamicPickup::StaticCreateClass()
    {
        static Fun_Runtime::cClass *dynamicPickupClass = new Fun_Runtime::cClass(0x118, "cDynamicPickup", 0x3B0);
        return *dynamicPickupClass;
    }

    // CD2 0x8270ACC8.
    cDynamicPickup::cDynamicPickup()
        : m_bMotionActive(false), m_fCantPickupTimer(0.0f), m_nPickupState(0), m_bEnablePositionReplication(true),
          m_pSpawnPoint(0), m_pGameMode(0)
    {
        m_vVelocity.Zero();
        m_iSymetrical = 0xD2;
    }

    // CD2 0x8270ADE8.
    cDynamicPickup::~cDynamicPickup()
    {
        ResetReplicatedClassForReuse();
    }

    // CD2 0x8270AEA8.
    Fun_Runtime::RetVal cDynamicPickup::Term()
    {
        cPickupBase::Term();
        TermReplicatedClass();
        CNetHashTable::NetObjectIDDelete(m_nObjectID, SNetworkHeader::eNDT_DynamicPickup);
        ResetReplicatedClassForReuse();
        return Ret_OK;
    }

    void cDynamicPickup::ReplicateHeaderData()
    {
        Fun_Runtime::Vec3 v(m_Position.x, m_Position.y, m_Position.z);
        v.w = 0.0f;
        cReplicatedClass::m_BitStream.WriteXMVECTOR3(v.v);
        cReplicatedClass::m_BitStream.WriteUInt32(GetOwnerShipTimeStamp());
    }

    void cDynamicPickup::ReplicateInitialFields()
    {
        SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, eRP_Position);
        Fun_Runtime::Vec3 v(m_Position.x, m_Position.y, m_Position.z);
        v.w = 0.0f;
        g_pActiveReplicationClass->_AllocateGlobalPosition(v.v, eRP_Position, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateUInt8(m_nPickupState, eRP_PickupState, sReplicatedField::WriteReliable);
        m_ForceReliableThisFrame = 1;
    }

    void cDynamicPickup::ReplicateFieldsWrite()
    {
        __vector4 v;
        m_Position.GetReplicatedVector(v);
        if (m_bEnablePositionReplication)
            ReplicateGlobalPosition(&v, eRP_Position);
        ReplicateUInt8(&m_nPickupState, eRP_PickupState);
    }

    void cDynamicPickup::ReplicateFieldsRead()
    {
        __vector4 vReplicated;
        if (ReplicateGlobalPosition(&vReplicated, eRP_Position))
        {
            Fun_Runtime::Vec3 vPosition;
            vPosition.Set(vReplicated.x, vReplicated.y, vReplicated.z);
            PICKUP::cPickupManager *pManager = PICKUP::g_pPickupManager;
            pManager->RemovePickupFromGrid(this);
            SetPosition(vPosition);
            pManager->AddPickupToGrid(this);
        }
        unsigned char nPickupState = m_nPickupState;
        if (ReplicateUInt8(&nPickupState, eRP_PickupState))
        {
            unsigned char nOldState = m_nPickupState;
            if (nPickupState != nOldState)
            {
                m_nPickupState = nPickupState;
                if (m_pGameMode)
                    m_pGameMode->OnPickupStateChanged(m_pNode, nOldState);
            }
        }
    }

    // CD2 0x8270B210.
    void cDynamicPickup::MakeAuthority()
    {
        if (!IsAuthority())
        {
            SetNetRole(eNR_Authority);
            m_nNodeID = Network::RetLocalNodeID();
            SetOwnerShipTimeStamp(Network::GetSharedTime());
            InitReplicatedClass(this, true);
        }
    }
}
