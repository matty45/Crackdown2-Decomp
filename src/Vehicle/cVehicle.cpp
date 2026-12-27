// src/Vehicle/cVehicle.cpp: Vehicle::cVehicle (include/Vehicle/cVehicle.h). The address range and its evidence are in
// config/splits.txt; RuffKing's object for it is cVehicle.obj. Definitions follow CD2's order: the static registrars'
// initializers (0x82FE9948..0x82FE9A70), then the functions from 0x826CC708.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "Vehicle/cVehicle.h"
#include "network/NetObjectID.h"
#include "PHYSICS/cNetDynamicBody.h"
#include "rws/classfactory.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "cd2/memory.h"
#include "VFX/cGlobalLight.h"
#include "Vehicle/cVehicleSeat.h"
#include "Network/netcrackdown.h"
#include "PHYSICS/cDynamicBodyInteractionData.h"
#include "Damage/cVehicleDamageManager.h"
#include "PLAYER/cPlayer.h"
#include "Vehicle/cGenVehicleProfile.h"
#include "AI/cDynamicObstacle.h"
#include "AI/cVehiclePickedUpEvent.h"
#include "AI/cVehicleDroppedEvent.h"
#include "AI/cHornSoundEvent.h"
#include "Equip/cCWSatchelCharge.h"
#include "GameRenderer/cLODClump.h"
#include "PHYSICS/cPathPhantomManager.h"
#include "VEHICLE_CONTROL/cHelicopterController.h"
#include "Havok/hkRigidBody.h"
#include "PHYSICS/cCustomMaterial.h"
#include "ExplosionManager/cExplosive.h"
#include "VFX/cParticleEffectInstance.h"
#include <new>
#include "network/cReplicationManager.h"

// CD2 0x82456188 (narrow basic_string(const char *)) and 0x82438A70 (its three-argument assign) are the shared
// out-of-line instantiations; declaring them external keeps CreateDynamicObstacle's calls out of line.
extern template std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> >::basic_string(
    const char *);
extern template std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> > &
    std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> >::assign(
        const std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> > &, size_t, size_t);

namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cVehiclePickedUpEvent::RetScriptTypeRegistration() const
    {
        return &g_cVehiclePickedUpEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cVehicleDroppedEvent::RetScriptTypeRegistration() const
    {
        return &g_cVehicleDroppedEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cHornSoundEvent::RetScriptTypeRegistration() const
    {
        return &g_cHornSoundEvent;
    }
}

namespace Fun_Runtime
{
    // CD2 0x826CC8F8: cVehicle's script methods.
    template <>
    void cScriptTypeRegistrar<Vehicle::cVehicle>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("RetPtrDriver", &Vehicle::cVehicle::RetDriver));
        m_lMethods.push_back(CreateScriptMethod("RetNumberOfSeats", &Vehicle::cVehicle::RetNumberOfSeats));
        m_lMethods.push_back(CreateScriptMethod("IsSeatOccupied", &Vehicle::cVehicle::IsSeatOccupied));
        m_lMethods.push_back(CreateScriptMethod("IsVehicleOccupied", &Vehicle::cVehicle::IsVehicleOccupied));
        m_lMethods.push_back(CreateScriptMethod("RetNumberOfOccupants", &Vehicle::cVehicle::RetNumberOfOccupants));
        m_lMethods.push_back(CreateScriptMethod("RetFirstAvailableSeat", &Vehicle::cVehicle::RetFirstAvailableSeat));
        m_lMethods.push_back(CreateScriptMethod("RetPtrPassenger", &Vehicle::cVehicle::RetPtrPassenger));
        m_lMethods.push_back(CreateScriptMethod("RetFwdMPH", &Vehicle::cVehicle::RetFwdMPH));
        m_lMethods.push_back(CreateScriptMethod("Detonate", &Vehicle::cVehicle::Detonate));
        m_lMethods.push_back(CreateScriptMethod("SetIsBeingHiJackedByAI", &Vehicle::cVehicle::SetIsBeingHiJackedByAI));
        m_lMethods.push_back(CreateScriptMethod("RetIsBeingHiJackedByAI", &Vehicle::cVehicle::RetIsBeingHiJackedByAI));
        m_lMethods.push_back(CreateScriptMethod("AllTyresInflated", &Vehicle::cVehicle::AllTyresInflated));
        m_lMethods.push_back(CreateScriptMethod("IsTyreInflated", &Vehicle::cVehicle::IsTyreInflated));
        m_lMethods.push_back(CreateScriptMethod("IsAPoliceVehicle", &Vehicle::cVehicle::IsAPoliceVehicle));
        m_lMethods.push_back(CreateScriptMethod("ActivatePoliceLights", &Vehicle::cVehicle::ActivatePoliceLights));
        m_lMethods.push_back(CreateScriptMethod("RetGetClearPosition", &Vehicle::cVehicle::RetGetClearPosition));
    }
}

namespace Vehicle
{
    const Fun_Runtime::cClass *cVehicle::ms_pcVehicleClass = &cVehicle::StaticCreateClass();

    // CD2 0x82FE9970: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cVehiclecNetDynamicBodyInheritRegistrar(
        cVehicle::StaticCreateClass(), PHYSICS::cNetDynamicBody::StaticCreateClass());

    // CD2 0x82FE99D8: the class factory builds a cVehiclePrototype from a packet.
    static RWS::CClassFactory::CRegistrar cVehicleRegistrar(
        "cVehicle", cVehicle::MakeNew, 0x1740, false);

    // CD2 0x82FE9A28: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cVehicleSpawningRegistrar(
        cVehicle::StaticCreateClass(), cVehicle::SpawnFromPrototype);

    // CD2 script-type registration names this child and parent.
    static Fun_Runtime::cScriptTypeRegistrar<cVehicle> cVehicleScriptRegistrar(
        "cVehicle", "cDynamicBody");

    const Fun_Runtime::cClass &cVehicle::RetClass() const
    {
        return *ms_pcVehicleClass;
    }

    RWS::CAttributeHandler *cVehicle::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cVehiclePrototype(packet);
    }

    const char *cVehicle::RetClassName() const
    {
        return "cVehicle";
    }

    RWS::CAttributeHandler *cVehicle::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cVehicle;
        return 0;
    }

    float cVehicle::RetTheoreticalMaxMPH()
    {
        return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
    }

    void cVehicle::Slot30()
    {
        cGameBase::Slot30();
    }

    float cVehicle::RetHardLockTargetDelay() const
    {
        return g_fVehicleHardLockTargetDelay;
    }

    void cVehicle::SetIsBeingHiJackedByAI(bool bHiJacked)
    {
        m_bIsBeingHiJackedByAI = bHiJacked;
    }

    Fun_Runtime::cClass &cVehicle::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x1, "cVehicle", 0x1740);
        return *descriptor;
    }
    cVehicle::~cVehicle()
    {
        UnLinkMsg(m_Msg_Vehicle_Controls);
        UnRegisterMsg(m_Msg_Vehicle_Controls);
    }

    // CD2 0x826CE338 (slot 317, RuffKing's SetupInitiallyDamaged): health from the damaged fraction, then every
    // threshold the health is at or below breaks the engine and blows the vehicle up.
    void cVehicle::SetupInitiallyDamaged(float fDamagedFraction)
    {
        SetHealth((1.0f - fDamagedFraction) * m_fFullHealthMultiplier * m_fFullHealth);
        m_fInitialDamageFraction = fDamagedFraction;
        for (int i = 3; i >= 0; i--)
        {
            if (m_fHealth <= g_8377AC80[i].m_fHealth)
            {
                m_bInitiallyBroken = true;
                SetEngineState(eENG_BROKEN);
                SetVehicleBlownUp(true, 0, 0, 0, true);
            }
        }
    }

    void cVehicle::HandleEvents(RWS::CMsg &pMsg)
    {
        if (pMsg.Id == m_Msg_Vehicle_Controls)
            SetControls(*static_cast<cVehicleControls *>(pMsg.pData));
    }

    const char *cVehicle::RetName() const
    {
        return m_strName.c_str();
    }

    // CD2 0x826CE520 (cDynamicObstacleOwner slot 0, so `this` is that +0x7A4 subobject): make the obstacle, size it
    // from the owning vehicle, and copy the obstacle's Kynapse name into the vehicle's name.
    void cVehicle::CreateDynamicObstacle()
    {
        cDynamicObstacleOwner::CreateDynamicObstacle();
        m_pDynamicObstacle->SetDimensions(this);
        Fun_Runtime::cStringc str(m_pDynamicObstacle->m_pcName);
        m_strName.assign(str, 0, -1);
    }

    unsigned char cVehicle::GetDynamicObstacleInput()
    {
        return m_pDynamicObstacle->GetInput(this);
    }

    void cVehicle::SetPingedFieldStatesForNode(unsigned char nNodeID)
    {
        // RuffKing's field 10; CD2's vehicle has two more replicated fields before it (+0xF0).
        SetFieldStateForNode(nNodeID, sReplicatedField::WriteAlwaysOnce, 12);
    }

    void cVehicle::OnAttachSatchelCharge(Equip::cCWSatchelCharge *pSatchel)
    {
        pSatchel->SetOwner(this);
    }

    bool cVehicle::CreateParts(const char **names, unsigned short count)
    {
        return LocateParts(names, count);
    }

    void cVehicle::Show()
    {
        m_pClump->SetVisibility(true);
    }

    // CD2 0x826D16C8 (slot 362): the engine's effect for the worst threshold the health is at or below, unless the
    // vehicle has blown up.
    void cVehicle::UpdateVFXDamage()
    {
        const float fHealth = RetHealthFraction();
        for (int i = 3; i >= 0; i--)
        {
            if (fHealth <= g_8377AC80[i].m_fHealth && !m_bBlownUp)
            {
                SpawnEngineVFX(g_8377AC80[i].m_nEffectId);
                return;
            }
        }
    }

    bool cVehicle::CalcHitMaterial(Fun_Runtime::Vec3 &HitPos, PHYSICS::cCustomMaterial *pMaterial)
    {
        pMaterial->m_AudioCollisionRef = 0;
        pMaterial->m_nCollisionFilterIndex = 11;
        pMaterial->m_PhysicsCollisionRef = 21;
        pMaterial->m_filterInfo = 11;
        if (!RetVehicleDamageManager() || !RetVehicleDamageManager()->RetDamageMorphManager())
            return false;
        return RetVehicleDamageManager()->RetDamageMorphManager()->CalcHitMaterial(HitPos, pMaterial);
    }

    void cVehicle::EventTriggerStartFire(CHARACTER::cCharacter *)
    {
        SpawnEngineVFX(cGenVehicleProfile::RetVehicleVFXID(4));
    }

    void cVehicle::EventTriggerEndFire()
    {
        if (m_pEngineVFXInstance)
        {
            m_pEngineVFXInstance->StopEmitters();
            m_pEngineVFXInstance->SetAsOrphan();
            m_pEngineVFXInstance->Release();
            m_pEngineVFXInstance = 0;
        }
        for (int i = 0; i < 2; i++)
        {
            if (m_apFirePointInstance[i])
            {
                m_apFirePointInstance[i]->StopEmitters();
                m_apFirePointInstance[i]->SetAsOrphan();
                m_apFirePointInstance[i]->Release();
                m_apFirePointInstance[i] = 0;
            }
        }
        m_nCurrentEngineEffectId = -1;
    }

    float cVehicle::RetFireRadius() const
    {
        return 1.5f;
    }

    // CD2 0x826D1DB0 (RuffKing's FindFirePoints; CD2 slot 14): set the clump's component frame, then resolve the
    // two "FIREPOINT_%d" frames into m_aFirePointFrames.
    bool cVehicle::HandlePhysicalResources(GOM::cObjectPrototype *pPrototype)
    {
        Ext_82296A48(this, m_pClump);
        for (int i = 0; i < 2; i++)
        {
            char acName[0x20];
            Fun_Runtime::StringPrintf(acName, 0x20, "FIREPOINT_%d", i);
            m_aFirePointFrames[i] = FindPartialNamedFrame(acName, m_pClump);
        }
        return true;
    }

    void cVehicle::StartEngine()
    {
        SetEngineState(eENG_STARTING);
        m_fEngineHazeTimer = 30.0f;
    }

    void cVehicle::StopEngine()
    {
        if (m_eEngineState == eENG_STARTING || m_eEngineState == eENG_RUNNING)
            SetEngineState(eENG_STOPPING);
        m_bEngineShutdown = true;
    }

    cFrame cVehicle::RetStartFrame(GameRenderer::cLODClump &pClump)
    {
        return FindPartialNamedFrame("BODY", &pClump);
    }

    bool cVehicle::EnterRenderableState(eResourcesType eResources)
    {
        bool bResult = PHYSICS::cDynamicBody::EnterRenderableState(eResources);
        if (m_bBlownUp)
            vf413();
        if (RetVehicleDamageManager())
            Ext_825FC7A8(RetVehicleDamageManager()->RetDamageMorphManager());
        Ext_826DA7C0(this);
        return bResult;
    }

    void cVehicle::ReleaseAttachedVFXInstance(VFX::cParticleEffectInstance **ppInstance)
    {
        if (*ppInstance)
        {
            for (int i = 0; i < 10; i++)
            {
                if (*ppInstance == m_aAttachedVFX[i].m_pInstance)
                {
                    m_aAttachedVFX[i].Terminate();
                    break;
                }
            }
            (*ppInstance)->Release();
            *ppInstance = 0;
        }
    }

    void cVehicle::tAttachedVFX::Terminate()
    {
        if (m_pInstance)
        {
            m_pInstance->StopEmitters();
            m_pInstance->SetAsOrphan();
            VFX::g_pParticleEffectManager->TerminateParticleEffect(m_pInstance);
            m_pInstance->Release();
            m_pInstance = 0;
        }
        // CD2 stores the null inside the guard and again after it; both stores are in its bytes.
        m_pInstance = 0;
        m_nFlags &= 0x3F;
    }

    void cVehicle::tAttachedVFX::Release()
    {
        if (m_pInstance)
        {
            m_pInstance->StopEmitters();
            m_pInstance->SetAsOrphan();
            m_pInstance->Release();
            m_pInstance = 0;
        }
        // CD2 stores the null inside the guard and again after it; both stores are in its bytes.
        m_pInstance = 0;
        m_nFlags &= 0x3F;
    }

    void cVehicle::SpawnAttachedVFX()
    {
        if (IsOnFire())
        {
            int nEffectId = cGenVehicleProfile::RetVehicleVFXID(4);
            SpawnEngineVFX(nEffectId);
            if (m_bBlownUp)
                SpawnFirePoints(nEffectId);
        }
        else
        {
            UpdateVFXDamage();
        }
    }

    // CD2 0x826D2FE8. Search the ten attached-VFX records for ppInstance's record, set its value/flag there, then
    // optionally release it and clear the caller's pointer.
    void cVehicle::SetAttachedVFXInstance(VFX::cParticleEffectInstance **ppInstance, float fValue, bool, bool bRelease)
    {
        if (*ppInstance)
        {
            for (int i = 0; i < 10; i++)
            {
                if (*ppInstance == m_aAttachedVFX[i].m_pInstance)
                {
                    m_aAttachedVFX[i].m_fValue = fValue;
                    m_aAttachedVFX[i].m_nFlags = (m_aAttachedVFX[i].m_nFlags & ~0x20) | 0x40 | (bRelease << 5);
                    break;
                }
            }
            if (bRelease)
            {
                (*ppInstance)->Release();
                *ppInstance = 0;
            }
        }
    }

    void cVehicle::CollisionEvent(float fDamage, PHYSICS::cBody *pOtherObject)
    {
        if (RetPtrVehicleController())
            RetPtrVehicleController()->CollisionEvent(fDamage, pOtherObject);
    }

    void cVehicle::EnterGhostState()
    {
        PHYSICS::cDynamicBody::EnterGhostState();
        if (RetVehicleDamageManager())
            RetVehicleDamageManager()->BreakConstraints();
    }

    void cVehicle::SetCollisionQuality(hkCollidableQualityType cqt)
    {
        if (m_PrevQualityType != cqt)
        {
            Ret_pRB()->getCollidableRw()->setQualityType(cqt);
            m_PrevQualityType = cqt;
        }
    }

    CHARACTER::cCharacterInterface *cVehicle::RetPtrPassenger(int nSeat)
    {
        if (RetNumberofVehicleSeats() <= nSeat)
            return 0;
        return m_VehicleSeats[nSeat]->RetOccupant();
    }

    int cVehicle::RetNumberOfSeats()
    {
        return m_VehicleSeats.size();
    }

    unsigned char cVehicle::RetCollisionLayer()
    {
        // The named local keeps CD2's direct call: passing the global expression itself lets LTCG clone a copy of
        // IsInVehicle specialized on that address (the second CD2 caller passes a value loaded earlier).
        PLAYER::cPlayer *pLocalPlayer = PLAYER::cPlayer::g_pLocalPlayer;
        return IsInVehicle(pLocalPlayer) ? 29 : 4;
    }

    cVehicleTurret *cVehicle::RetVehicleTurret(int nTurret)
    {
        if ((int)m_VehicleTurrets.size() > nTurret && m_VehicleTurrets[nTurret].RetTurret())
            return &m_VehicleTurrets[nTurret];
        return 0;
    }

    bool cVehicle::IsInVehicle(cNonGameBase *pObject)
    {
        for (unsigned int i = 0; i < m_VehicleSeats.size(); i++)
        {
            if (pObject && m_VehicleSeats[i]->RetOccupant() == pObject)
                return true;
        }
        return false;
    }

    // CD2's seat numbers here count from 1.
    bool cVehicle::IsSeatOccupied(unsigned int nSeat)
    {
        unsigned int nIndex = nSeat - 1;
        if (m_VehicleSeats.size() > nIndex && m_VehicleSeats[nIndex]->RetOccupant())
            return true;
        return false;
    }

    bool cVehicle::IsSeatIndexOccupied(unsigned int nSeat)
    {
        if (m_VehicleSeats.size() > nSeat && m_VehicleSeats[nSeat]->RetOccupant())
            return true;
        return false;
    }

    bool cVehicle::CanSeatDoorBeClosed(unsigned int nSeat)
    {
        Damage::cVehicleDoor *pDoor = 0;
        if (RetVehicleDamageManager())
            pDoor = RetVehicleDamageManager()->RetDoorBySeatID(nSeat);
        if (pDoor)
            return pDoor->CanBeClosed();
        return false;
    }

    void cVehicle::OpenSeatDoor(unsigned int nSeat, float fOpenFraction)
    {
        Damage::cVehicleDoor *pDoor = 0;
        if (RetVehicleDamageManager())
            pDoor = RetVehicleDamageManager()->RetDoorBySeatID(nSeat);
        if (pDoor)
            pDoor->Open(fOpenFraction);
    }

    void cVehicle::RemoveSeatDoorMotor(unsigned int nSeat)
    {
        if (!RetVehicleDamageManager())
            return;
        Damage::cVehicleDoor *pDoor = RetVehicleDamageManager()->RetDoorBySeatID(nSeat);
        if (pDoor)
            pDoor->RemoveMotor();
    }

    // CD2 0x826D6F48: the seat on the other side of the same row. A seat that does not exist is returned as it is.
    unsigned int cVehicle::RetSwapSeat(unsigned int nSeat)
    {
        if (!RetVehicleSeat(nSeat))
            return nSeat;
        return RetVehicleSeat(nSeat)->m_nSeatSide == eSS_Left ? nSeat + 1 : nSeat - 1;
    }

    bool cVehicle::IsOkToInteract()
    {
        return IsOnGround() && IsUpRight() && IsDoorAngleOk() && !IsSufficientlyInWater() && !IsSeatDoorLocked(0)
            && !IsInFadeToDeleteFinalStage();
    }

    bool cVehicle::IsNearTurret(CHARACTER::cCharacter *pCharacter, unsigned int nTurret, char &nAttachPoint, float &fDist)
    {
        cVehiclePrototype *pPrototype = static_cast<cVehiclePrototype *>(m_pPrototype);
        return IsNearTurret(pCharacter, nTurret, pPrototype->m_VehicleSeatEntranceAngle,
            pPrototype->m_VehicleSeatEntranceXZDistTolerance, nAttachPoint, fDist);
    }

    bool cVehicle::ShouldWeGiveInteractPermission(cNonGameBase *pNonGameBase, PHYSICS::cDynamicBodyInteractionData *pInteractionData)
    {
        bool bResult = false;
        switch (pInteractionData->m_eInteraction)
        {
        case PHYSICS::eDBIT_INTERACT:
            bResult = PHYSICS::cDynamicBody::ShouldWeGiveInteractPermission(pNonGameBase, pInteractionData);
            break;
        case PHYSICS::eDBIT_TRY_TO_EJECT_CHARCTER:
            HanldTryToEjectInteractPermissionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        case PHYSICS::eDBIT_TRY_TO_ENTER:
            HandleTryToEnterInteractPermissionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        case PHYSICS::eDBIT_TRY_TO_EXIT:
            HandleTryToExitInteractPermisiionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        case PHYSICS::eDBIT_TRY_TO_CLOSE_DOOR:
            HandleTryToCloseDoorInteractionPermissionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        case PHYSICS::eDBIT_TRY_TO_CLOSE_ALTERNATIVE_DOOR:
            HandleTryToCloseAlterantiveDoorPermissionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        case PHYSICS::eDBIT_TRY_TO_SWAP_SEATS:
            HandleTryToSwapSeatsInteractionPermissionQuery(pInteractionData, pNonGameBase, bResult);
            break;
        }
        return bResult;
    }

    unsigned int cVehicle::RetNumberOfOccupants()
    {
        unsigned int nOccupants = 0;
        for (unsigned int i = 0; i < m_VehicleSeats.size(); i++)
        {
            if (m_VehicleSeats[i]->RetOccupant())
                nOccupants++;
        }
        return nOccupants;
    }

    unsigned int cVehicle::RetSeatsInUse()
    {
        unsigned int nMask = 0;
        for (unsigned int i = 0; i < m_VehicleSeats.size(); i++)
        {
            if (m_VehicleSeats[i]->RetOccupant() || m_VehicleSeats[i]->RetInteractor())
                nMask |= 1 << i;
        }
        return nMask;
    }

    bool cVehicle::IsSelfActivated()
    {
        return IsAlive() && RetDriver() && RetDriver()->IsAlive();
    }

    void cVehicle::Detonate(CHARACTER::cCharacterInterface *pAttacker)
    {
        BlowUp(0, pAttacker, 4, true);
    }

    unsigned short cVehicle::RetCollisionSystemGroup()
    {
        return m_nSystemGroup;
    }

    hkCollidableQualityType cVehicle::RetCollidableQuality(hkMotion::MotionType)
    {
        return m_bPlayerInteracting ? HK_COLLIDABLE_QUALITY_CRITICAL : HK_COLLIDABLE_QUALITY_MOVING;
    }

    void cVehicle::CreateObjectPathPhantom()
    {
        m_pObjectPathPhantom = PHYSICS::GetPathPhantomManager()->RequestObjectPathPhantom(this,
            static_cast<cVehiclePrototype *>(m_pPrototype)->m_fVehicleSoundVolume);
    }

    bool cVehicle::IsPlayerDriver()
    {
        return RetDriver() && RetDriver()->IsA(*PLAYER::cPlayer::ms_pcPlayerClass);
    }

    bool cVehicle::IsPlayerInVehicle()
    {
        for (unsigned int i = 0; i < m_VehicleSeats.size(); i++)
        {
            if (m_VehicleSeats[i]->RetOccupant()
                && m_VehicleSeats[i]->RetOccupant()->IsA(*PLAYER::cPlayer::ms_pcPlayerClass))
                return true;
        }
        return false;
    }

    cVehicle::cVehiclePrototype::~cVehiclePrototype()
    {
    }

    void cVehicle::SetPhysicsLOD(unsigned char nNewLOD)
    {
        if (m_nPhysicsLOD != nNewLOD)
        {
            unsigned char nPrevLOD = m_nPhysicsLOD;
            m_nPhysicsLOD = nNewLOD;
            EventPhysicsLODChange(nPrevLOD, nNewLOD);
        }
    }

    void cVehicle::UpdateRenderMatrix()
    {
        PHYSICS::cBody::UpdateRenderMatrix();
        UpdateAttachedSatchelCharges();
    }

    bool cVehicle::vf280(const Fun_Runtime::Vec3 &vecPos)
    {
        if (m_pExplosive)
            return ExplosionManager::Ext_823B8418(m_pExplosive, RetPosition(), vecPos);
        else
            return false;
    }

    void cVehicle::EndInterpolationOptional()
    {
        if (g_CullVehicleInterpOnCollision)
            m_bNetworkInterpolationActive = false;
    }

    unsigned char cVehicle::GetForceOpenMask()
    {
        unsigned char nMask = 0;
        for (int i = 0; i < 4; i++)
        {
            if (m_ForceOpen[i])
                nMask |= 1 << i;
        }
        return nMask;
    }

    void cVehicle::SetVehicleLightAlpha(VFX::cGlobalLight **paLight, float fAlpha, unsigned char nCount)
    {
        int nRemaining = nCount;
        if (nRemaining > 0)
        {
            VFX::cGlobalLight **pLight = paLight;
            do
            {
                if (*pLight)
                    (*pLight)->SetAlphaPercent(fAlpha);
                ++pLight;
            } while (--nRemaining != 0);
        }
    }

    bool cVehicle::IsLightActive(VFX::cGlobalLight *pLight, unsigned char, unsigned char)
    {
        if (pLight)
            return !pLight->IsDamaged();
        return true;
    }

    void cVehicle::UpdateNetworkInterpolation(float dT)
    {
        PHYSICS::cNetDynamicBody::UpdateNetworkInterpolation(dT, g_EnableNewVehicleInterp);
    }

    void cVehicle::HandleTryToCloseDoorInteractionPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData,
        cNonGameBase *pNonGameBase, bool &bInteractionResult)
    {
        unsigned int nSeat = pInteractionData->m_nSubItem;
        float fDist;
        bool bMirrored;
        if (CanSeatDoorBeClosed(nSeat) && IsUpRight()
            && IsNearDoor(static_cast<CHARACTER::cCharacter *>(pNonGameBase), nSeat, fDist, bMirrored))
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_CLOSE_DOOR;
            bInteractionResult = true;
        }
        else
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_CLOSE_DOOR_FAIL;
            bInteractionResult = false;
        }
    }

    // CD2 0x826DEA30, slot 424: the door of the seat beside the one asked for can be closed when that seat is free.
    void cVehicle::HandleTryToCloseAlterantiveDoorPermissionQuery(PHYSICS::cDynamicBodyInteractionData *pInteractionData,
        cNonGameBase *pNonGameBase, bool &bInteractionResult)
    {
        unsigned int nSeat = RetSwapSeat(pInteractionData->m_nSubItem);
        cVehicleSeat *pSeat = RetVehicleSeat(nSeat);
        if (pSeat && pSeat->RetStatus() == eVSS_Unoccupied && CanSeatDoorBeClosed(nSeat) && IsUpRight())
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_CLOSE_ALTERNATIVE_DOOR;
            bInteractionResult = true;
        }
        else
        {
            pInteractionData->m_eInteraction = PHYSICS::eDBIT_CLOSE_DOOR_FAIL;
            bInteractionResult = false;
        }
    }

    float cVehicle::RetNetworkDoorOpenCloseSpeed(unsigned char)
    {
        return 0.1f;
    }

    void cVehicle::vf381(unsigned char nNodeID)
    {
        unsigned int nObjectID = RetUniqueID();
        if (nObjectID != 0 && nNodeID != 0xFF)
            Network::g_pReplicationManager->SendInitRequestPacket(nObjectID, 32, SNetworkHeader::eNDT_Vehicle, nNodeID, false, 0);
    }

    void cVehicle::PickUpAudio()
    {
        if (m_VehicleAudio.IsRegistered())
            m_VehicleAudio.PostPickedUpEvent();
    }

    void cVehicle::WaterEntryAudio(float fImpulseValue)
    {
        if (m_VehicleAudio.IsRegistered())
            m_VehicleAudio.PostWaterEntryEvent(fImpulseValue);
    }

    void cVehicle::WaterExitAudio(float fImpulseValue)
    {
        if (m_VehicleAudio.IsRegistered())
            m_VehicleAudio.PostWaterExitEvent(fImpulseValue);
    }

    // CD2 0x826DD928: registry accessor shared by several classes; the descriptive name is ours. The explicit null
    // branch after the call is CD2's own (it returns the lookup's pointer only when non-null).
    void *RetObjectFromID(unsigned int nUniqueID)
    {
        if (nUniqueID == 0xFFFFFFFF)
            return 0;
        void *pObject = CNetHashTable::NetObjectIDFind(nUniqueID, SNetworkHeader::eNDT_Vehicle);
        if (pObject)
            return pObject;
        return 0;
    }

    void cVehicle::vf430()
    {
        if (!Ext_822F0668())
            return;
        if (m_eNetRole == eNR_Authority)
        {
            if (!m_bNetSquadActive && vf433())
            {
                vf431();
                m_bNetSquadActive = true;
            }
        }
        else
        {
            m_nNetSquadState = 0;
            m_fNetSquadTimer = 0.0f;
        }
    }

    PHYSICS::cNetDynamicBody::eArbitrationResult cVehicle::ArbitrateOwnership(unsigned char nNodeID, unsigned int TimeStamp)
    {
        if (RetVehicleDamageManager() && RetVehicleDamageManager()->m_nBrakeUpState)
            return eAR_ThisNodeWon;
        return PHYSICS::cNetDynamicBody::ArbitrateOwnership(nNodeID, TimeStamp);
    }

}
