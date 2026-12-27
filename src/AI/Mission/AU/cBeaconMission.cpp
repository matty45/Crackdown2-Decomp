// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/inheritance_registrar.h"
#include "AI/cBeaconMission.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"
#include "Crowd/cCrowdCD2.h"
#include "Crowd/cCrowdZoneRuntime.h"
#include "ExplosionManager/tExplosionData.h"
#include "PLAYER/cPlayer.h"
#include "CHARACTER/cCharacter.h"
#include "gom/game_base.h"
#include "AI/cMissionCriticalPropSpawnPoint.h"
#include "unknown/cLaunchPadLocation.h"
#include "Network/SNetGlobalData.h"
#include "fun_runtime/maths.h"

// Reference free helper (RuffKing 0x823ABE18); CD2 0x82461D30.
int RetInterpolationType(unsigned int nValue)
{
    switch (nValue)
    {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    default:
        return 0;
    }
}

// Reference-named (RuffKing); CD2 0x82466B90. Normalises the timer to nine steps, clamps the
// index to the ten-point table and interpolates between neighbouring values.
float InterpolatePoints(float fCurrentTimer, float fFullDuration, float const *fPoints)
{
    float fraction;
    int index;
    {
        // The scope reuses intPart's 0x58 slot for index, as CD2 does; the double->float
        // conversion is CD2's frsp before fctiwz.
        double intPart;
        fraction = (float)modf(fCurrentTimer / (fFullDuration * (1.0f / 9.0f)), &intPart);
        index = (int)(float)intPart;
    }
    index = Fun_Runtime::Clamp(index, 0, 9);
    // CD2 zero-extends the clamped index's low byte before scaling it (clrlslwi).
    return (1.0f - fraction) * fPoints[(unsigned char)index] + fPoints[(unsigned char)index + 1] * fraction;
}

namespace AI
{
    const Fun_Runtime::cClass *cBeaconMission::ms_pcBeaconMissionClass = &cBeaconMission::StaticCreateClass();

    cBeaconMission::cBeaconMission() {}

    const Fun_Runtime::cClass &cBeaconMission::RetClass() const
    {
        return *ms_pcBeaconMissionClass;
    }

    const char *cBeaconMission::RetClassName() const
    {
        return "cBeaconMission";
    }

    bool cBeaconMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcBeaconMissionClass->IsA(c);
    }

    void cBeaconMission::NotifySquadDead(Activity::cSquadSpawnPoint *)
    {
        ++m_nNumInitialSquadsDead;
    }

    RWS::CAttributeHandler *cBeaconMission::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cBeaconMission();
    }
}

static RWS::CClassFactory::CRegistrar cBeaconMissionRegistrar(
    "cBeaconMission", AI::cBeaconMission::MakeNew, 0x2300, false);

namespace ExplosionManager
{
    tExplosionData::tExplosionData()
        : nLevel(0), bVisible(false), pInstigator(0), pAttacker(0), nActivationType(0), eDT(eDT_Explosion),
          nMaterialId(0), nChainLength(0), bApplyDecal(true), bHEExplosion(false), m_word78(3)
    {
    }
}

namespace AI
{
    Fun_Runtime::cClass &cBeaconMission::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cBeaconMissionClass = new Fun_Runtime::cClass(0x205C3, "cBeaconMission", 0x2300);
        return *cBeaconMissionClass;
    }

    // CD2 0x82F88C20: runtime mission inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cBeaconMissioncMissionInheritRegistrar(
        AI::cBeaconMission::StaticCreateClass(), AI::cMission::StaticCreateClass());

    void cBeaconMission::InitReplication()
    {
        if (Network::IsHost())
        {
            m_nNodeID = Network::RetLocalNodeID();
            SetReplicatedObjectID(RetMissionID());
            InitReplicatedClass(this, false);
            SetNetRole(eNR_Authority);
        }
        else
            SetNetRole(eNR_DumbProxy);

        if (m_pBeaconTargetSpawnPoint)
            m_pBeaconTargetSpawnPoint->InitReplication();
        if (m_pSWGTTargetSpawnPoint)
            m_pSWGTTargetSpawnPoint->InitReplication();
        if (m_pWFDRTTargetSpawnPoint)
            m_pWFDRTTargetSpawnPoint->InitReplication();
        for (unsigned char i = 0; i < 4; ++i)
            m_apShieldPanelSpawnPoints[i]->InitReplication();
    }

    void cBeaconMission::ReplicateInitialFields()
    {
        cMission::ReplicateInitialFields();
        cReplicatedClass *pRep = g_pActiveReplicationClass;
        pRep->_AllocateUInt32(m_nBreachHoleStates, 4, sReplicatedField::WriteReliable);
        pRep->_AllocateUInt32(m_nMissionStateSharedStartTime, 5, sReplicatedField::WriteReliable);
    }

    // CD2 0x824648D0: RuffKing's ReplicateFields. On a read, the breach holes take their three-bit states from the
    // packed word, the first hole the highest bits.
    void cBeaconMission::ReplicateFields()
    {
        cMission::ReplicateFields();
        unsigned int nBreachHoleStates = m_nBreachHoleStates;
        unsigned int nSharedStartTime = m_nMissionStateSharedStartTime;
        bool bBreachHoleStates = ReplicateUInt32(&nBreachHoleStates, eRF_BreachHoleStates);
        ReplicateUInt32(&nSharedStartTime, eRF_CurrentStageSharedStart);
        if (m_iReadWrite == 199)
        {
            if (bBreachHoleStates)
            {
                m_nBreachHoleStates = nBreachHoleStates;
                unsigned char nIndex = static_cast<unsigned char>(m_vBreachHoles.size());
                if (nIndex)
                {
                    for (vBreachHole::iterator it = m_vBreachHoles.begin(); it != m_vBreachHoles.end(); ++it)
                    {
                        (*it)->ChangeState(static_cast<cBreachHole::eBreachHoleState>(
                            (m_nBreachHoleStates >> ((nIndex - 1) * 3)) & 7));
                        --nIndex;
                    }
                }
            }
            if (m_nMissionStateSharedStartTime != nSharedStartTime)
            {
                m_nMissionStateSharedStartTime = nSharedStartTime;
                Network::UpdateSharedTimeFromPacketTimestamp(nSharedStartTime);
                m_bNeedsStateStartTimeUpdate = true;
            }
        }
    }

    void cBeaconMission::OnLeaveGlobalMissionState(etGlobalMissionState nState)
    {
        switch (nState)
        {
        case eGMS_Complete:
            if (m_pActivationZone)
                m_pActivationZone->Hide();
            break;
        case eGMS_Incomplete:
            for (Fun_Runtime::cVector<cMissionActivationCylinder *>::iterator it = m_vContainmentZones.begin();
                 it != m_vContainmentZones.end(); ++it)
                (*it)->TermTriggerZone();
            break;
        }
    }

    void cBeaconMission::Deactivate()
    {
        if (PLAYER::RetLocalPlayerCharacter())
            PLAYER::RetLocalPlayerCharacter()->RetActionManager().ClearMissionFlag();
        cMission::Deactivate();
    }

    void cBeaconMission::OnClientMissionStateNotification(unsigned char nMissionState, unsigned char)
    {
        switch (m_eMissionState)
        {
        case eBMS_RaisingWFDRT:
        case eBMS_ChargingBeacon:
        case eBMS_ChargingSWGT:
            if (nMissionState == eBMS_RaisingWFDRT)
                SetMissionState(eBMS_Failed, true);
            break;
        case eBMS_EnRoute:
            if (nMissionState == eBMS_EnRoute)
                SetMissionState(eBMS_Dropping, true);
            break;
        }
    }

    void cBeaconMission::Load(SaveGame::cLoadStream *pStream)
    {
        pStream->Read(&m_fLastMissionPhase, 4);
        pStream->Read(&m_fMissionCompletePhase, 4);
        pStream->Read(&m_nNumDaysPassed, 4);
        pStream->Read(&m_nPhase2SpecialCaseSpawnSkip, 4);
        pStream->Read(&m_nPhase3SpecialCaseExtraDay, 4);
        if (m_nNumDaysPassed != -1000 && gpCCD2 && !m_zonesInitialised)
        {
            SetBeaconZones(m_nNumDaysPassed + m_nPhase2SpecialCaseSpawnSkip + m_nPhase3SpecialCaseExtraDay);
            LinkToTrafficZones();
            m_zonesInitialised = true;
            m_validLoadedData = true;
        }
        cMission::Load(pStream);
    }

    void cBeaconMission::Save(SaveGame::cSaveStream *pStream)
    {
        pStream->WriteUInt32(&m_fLastMissionPhase);
        pStream->WriteUInt32(&m_fMissionCompletePhase);
        pStream->WriteUInt32(&m_nNumDaysPassed);
        pStream->WriteUInt32(&m_nPhase2SpecialCaseSpawnSkip);
        pStream->WriteUInt32(&m_nPhase3SpecialCaseExtraDay);
        cMission::Save(pStream);
    }

    void cBeaconMission::NotifyDeliveryStart(int nHeliID)
    {
        m_nHeliID = nHeliID;
        if (nHeliID != 0)
            SetMissionState(eBMS_EnRoute, true);
        else
            SetMissionState(eBMS_AbortDelivery, true);
    }

    void cBeaconMission::NotifyDeliveryFinish(bool bSuccess)
    {
        if (!bSuccess && m_eMissionState != eBMS_Resetting)
            ResetMission();
    }

    void cBeaconMission::NotifyDeliveryDrop(bool bSuccess)
    {
        if (bSuccess)
        {
            if (IsAuthority())
                SetMissionState(eBMS_Dropping, true);
            else
            {
                Ext_822E2110(this, eBMS_EnRoute);
                SetMissionState(eBMS_Pending_Dropping, true);
            }
        }
    }

    bool cBeaconMission::IsLocalPlayerNearby() const
    {
        if (m_eGlobalMissionState == eGMS_Incomplete)
            return m_bLocalPlayerInMissionArea;
        return Ext_824674D0(this);
    }

    bool cBeaconMission::IsPosInMissionZone(Fun_Runtime::Vec3 vTestPos)
    {
        for (Fun_Runtime::cVector<cMissionActivationCylinder *>::iterator it = m_vContainmentZones.begin();
             it != m_vContainmentZones.end(); ++it)
        {
            if ((*it)->IsWithin(vTestPos))
                return true;
        }
        return false;
    }

    bool cBeaconMission::IsLocalPlayerInContainmentZone()
    {
        if (PLAYER::RetLocalPlayerCharacter())
        {
            Fun_Runtime::Vec3 vPlayerPos = PLAYER::RetLocalPlayerCharacter()->RetScriptPosition();
            return IsPosInMissionZone(Fun_Runtime::Vec3(vPlayerPos.x, vPlayerPos.y, vPlayerPos.z));
        }
        return false;
    }

    void cBeaconMission::SetBeaconZones(int numDaysPassed)
    {
        if (Network::IsHost())
        {
            for (Fun_Runtime::cVector<RWS::RWSGUID>::iterator it = m_vAffectedZones.begin();
                 it != m_vAffectedZones.end(); ++it)
            {
                cCrowdZoneRuntime *pZone = CrowdZoneFindZone(*it);
                pZone->SetZoneNextDensity(numDaysPassed, m_nDaysToReset);
                pZone->SetLinkedBeaconMission(this);
            }
        }
    }

    void cBeaconMission::TickJumpPadActivation()
    {
        if (PLAYER::cPlayer::g_pLocalPlayer)
        {
            // CD2 materialises the final term as a bool value (cntlzw/extrwi); the ternary reproduces that,
            // where the plain `||` chain compiles the compare as a branch instead.
            bool bMissionStateActive = (m_eGlobalMissionState == eGMS_Uncompletable
                || m_eGlobalMissionState == eGMS_Complete) ? true : m_eMissionState == eBMS_Blocked;
            if (bMissionStateActive)
            {
                if (IsLocalPlayerNearby())
                {
                    if (!m_bJumpPadsActive)
                    {
                        tJumpPadList::iterator end = m_vJumpPads.end();
                        for (tJumpPadList::iterator it = m_vJumpPads.begin(); it != end; ++it)
                            (*it)->RetLaunchPad()->Activate();
                        m_bJumpPadsActive = true;
                    }
                    return;
                }
            }
        }
        if (m_bJumpPadsActive)
        {
            tJumpPadList::iterator end = m_vJumpPads.end();
            for (tJumpPadList::iterator it = m_vJumpPads.begin(); it != end; ++it)
                (*it)->RetLaunchPad()->Deactivate();
            m_bJumpPadsActive = false;
        }
    }

    void cBeaconMission::ResetMission()
    {
        if (IsAuthority())
            SetMissionState(eBMS_Resetting, true);
        else
        {
            Ext_822E2110(this, eBMS_RaisingWFDRT);
            SetMissionState(eBMS_Pending_Failed, true);
        }
    }

    void cBeaconMission::OnMissionCriticalPropDestroyed(cMissionCriticalPropSpawnPoint *pSpawnPoint)
    {
        if (pSpawnPoint == m_pBeaconTargetSpawnPoint && m_pSWGTTargetSpawnPoint)
        {
            cGameBase *pSpawned = static_cast<cGameBase *>(m_pSWGTTargetSpawnPoint->RetSpawnedObject());
            if (pSpawned)
                pSpawned->Kill(0);
        }
    }
}
