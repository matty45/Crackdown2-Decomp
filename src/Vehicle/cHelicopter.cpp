// src/Vehicle/cHelicopter.cpp: Vehicle::cHelicopter (include/Vehicle/cHelicopter.h). Definitions follow CD2's order: the
// static registrars' initializers (0x82FE84C0..0x82FE85A0), then the functions from 0x826B8A78.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "Vehicle/cHelicopter.h"
#include "rws/classfactory.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include <new>
#include "VEHICLE_CONTROL/cHelicopterController.h"
#include "CHARACTER/cCharacter.h"
#include "Sim/cTimeOfDay.h"
#include "VFX/cGlobalLight.h"

namespace Vehicle
{
    const Fun_Runtime::cClass *cHelicopter::ms_pcHelicopterClass = &cHelicopter::StaticCreateClass();

    // CD2 0x82FE84E8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cHelicoptercVehicleInheritRegistrar(
        cHelicopter::StaticCreateClass(), cVehicle::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cHelicopterRegistrar(
        "cHelicopter", cHelicopter::MakeNew, 0x2DB0, false);

    // CD2 0x82FE85A0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cHelicopterSpawningRegistrar(
        cHelicopter::StaticCreateClass(), cHelicopter::SpawnFromPrototype);

    const Fun_Runtime::cClass &cHelicopter::RetClass() const
    {
        return *ms_pcHelicopterClass;
    }

    bool cHelicopter::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHelicopterClass->IsA(c);
    }

    RWS::CAttributeHandler *cHelicopter::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHeliPrototype(packet);
    }

    const char *cHelicopter::RetClassName() const
    {
        return "cHelicopter";
    }

    RWS::CAttributeHandler *cHelicopter::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cHelicopter;
        return 0;
    }

    float cHelicopter::RetTheoreticalMaxMPH()
    {
        return m_pHeliPrototype->m_fMaxThrustVelo * 2.237f;
    }

    cPintleMount *cHelicopter::RetPintleMount(unsigned char nIdx)
    {
        return &m_aTurrets[nIdx];
    }

    // CD2 0x826B8B28: RuffKing's inline accessor (its out-of-line copy here); the vehicle's controller when it is a
    // helicopter controller.
    VEHICLE_CONTROL::cHelicopterController *cHelicopter::RetPtrHeliController()
    {
        if (RetPtrVehicleController() &&
            RetPtrVehicleController()->IsA(*VEHICLE_CONTROL::cHelicopterController::ms_pcHelicopterControllerClass))
            return static_cast<VEHICLE_CONTROL::cHelicopterController *>(RetPtrVehicleController());
        return 0;
    }

    Fun_Runtime::cClass &cHelicopter::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cHelicopterClass = new Fun_Runtime::cClass(0x675, "cHelicopter", 0x2DB0);
        return *cHelicopterClass;
    }

    cHelicopter::~cHelicopter()
    {
        UnLinkMsg(iMsgTODDusk);
        UnLinkMsg(iMsgTODDawn);
    }

    // CD2 0x826BB548: RuffKing's TurnOnLights, without its reference-only bForce argument. Switches on each of the
    // helicopter's three light arrays once and records that they are on.
    void cHelicopter::TurnOnLights()
    {
        if (m_bLightsEnabled)
            return;
        TurnOnVehicleLights(&m_apSpotLightVFX[0], 1, eVLT_SpotLight);
        TurnOnVehicleLights(&m_apWarningLightVFX[0], 2, eVLT_WarningLight);
        TurnOnVehicleLight(&m_apTailLightVFX[0], &m_aTailLightInfo[0], 1, eVLT_TailLight);
        m_bLightsEnabled = true;
    }

    // CD2 0x826BB670: RuffKing's cHelicopter::TurnOnVehicleLights. Switches on each light the vehicle reports active.
    void cVehicle::TurnOnVehicleLights(VFX::cGlobalLight **paLight, unsigned char nCount, eVehicleLightType eType)
    {
        for (int i = 0; i < nCount; ++i)
        {
            if (IsLightActive(paLight[i], eType, i) && paLight[i])
                paLight[i]->SetMode(1);
        }
    }

    void cHelicopter::vf374()
    {
        unsigned char nValue = m_VehicleControls.m_nReplicatedFlag;
        SetFieldStateForCurrentNode(sReplicatedField::WriteSkip, 11);
        g_pActiveReplicationClass->_AllocateUInt8(nValue, 11, sReplicatedField::Normal);
    }

    bool cHelicopter::CheckForReplicationActivation(unsigned int *nRetCode)
    {
        bool bResult = cVehicle::CheckForReplicationActivation(nRetCode);
        if (m_nAttachedObjectIDField && !m_pCarriedObj)
            return false;
        return bResult;
    }

    void cHelicopter::CalculateLOD(int nNodeID)
    {
        cVehicle::CalculateLOD(nNodeID);
    }

    void cHelicopter::LeavePhysicalState()
    {
        if (RetPtrHeliController())
            RetPtrHeliController()->HandleLeavePhysicalState();
        cVehicle::LeavePhysicalState();
    }

    unsigned char cHelicopter::RetAVCount() const
    {
        if (m_nAVCount)
            return m_nAVCount;
        if (!m_b1A2C || !m_b1D6F)
            return false;
        return true;
    }

    bool cHelicopter::IsInAnyActivityVolume()
    {
        if (m_nAVCount || (m_b1A2C && m_b1D6E))
            return true;
        return false;
    }

    bool cHelicopter::Slot58()
    {
        if (m_n74 || (m_b1A2C && m_b1D6F))
            return true;
        return false;
    }

    bool cHelicopter::IsOnGround()
    {
        if (!m_pCarriedObj)
            return cVehicle::IsOnGround();
        return false;
    }

    unsigned char cHelicopter::RetNumPointsOfInterest()
    {
        return m_nPoiCount;
    }

    GOM::cPointOfInterest *cHelicopter::RetPointOfInterest(int nPoint)
    {
        if (nPoint < m_nPoiCount)
            return &m_POI[nPoint];
        return 0;
    }

    bool cHelicopter::CanUseSeat(short nSeatID)
    {
        if (nSeatID != 0)
        {
            if (m_fCurrentArmRot != m_fMinArmRot || !m_bDeployArms)
                return false;
            if (m_VehicleSeats.empty())
                return false;
            if (m_VehicleSeats[0]->RetOccupant() == 0)
                return false;
            if ((int)m_VehicleSeats.size() > nSeatID && m_VehicleSeats[nSeatID]->RetOccupant())
                return false;
        }
        return true;
    }

    void cHelicopter::HandleTryToEnterInteractPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData,
        cNonGameBase *pNonGameBase, bool &bInteractionResult)
    {
        if (pInteractionData->m_nSubItem == 0 || (m_fCurrentArmRot == m_fMinArmRot && m_bDeployArms))
            cVehicle::HandleTryToEnterInteractPermissionQuery(pInteractionData, pNonGameBase, bInteractionResult);
        else
            bInteractionResult = false;
    }

    void cHelicopter::HandleTryToExitInteractPermisiionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData,
        cNonGameBase *pNonGameBase, bool &bInteractionResult)
    {
        if (pInteractionData->m_nSubItem > 0)
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_EXIT_FAIL;
        pInteractionData->m_eInteraction = PHYSICS::eDBIT_NONE;
        bInteractionResult = true;

        CHARACTER::cCharacter *pCarryingCharacter = m_pCarryingCharacter;
        if (pCarryingCharacter && (pCarryingCharacter->RetActionManager().m_nFlags5E0 & 0x8))
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_EXIT_FAIL;
        }
        else if (vf337())
        {
            vf339(1);
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_EXIT_RETRY;
        }
        else
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_EXIT_BAIL;
        }
    }

    bool cHelicopter::IsOkToInteract()
    {
        bool bOk = false;
        if (IsUpRight() && IsDoorAngleOk() && !IsSufficientlyInWater() && !IsDrivenByAI() && !IsInFadeToDeleteFinalStage())
            bOk = true;
        return bOk;
    }

    void cHelicopter::RebuildPhysicsForCollisionChanges()
    {
        if (m_bCollisionStateChanged)
        {
            LeavePhysicalState();
            EnterPhysicalState();
            m_bCollisionStateChanged = false;
        }
    }
}
