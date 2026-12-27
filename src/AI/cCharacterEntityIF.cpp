// src/AI/cCharacterEntityIF.cpp
//
// Class: cCharacterEntityIF (namespace: AI). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cCharacterEntityIF.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/AI/cCharacterEntityIF.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/AI/cCharacterEntityIF.cpp

// Open: 0x823EC378, a boolean accessor, is slot 7 of nine vtables whose class is not modelled.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/member_script_method.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/pointer_list_impl.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "CHARACTER/cCharacterInterface.h"
#include "Vehicle/cVehicle.h"
#include "AI/cCharacterEntityIF.h"
#include "AI/cAiPlayer.h"
#include "AI/cAiTargetInfo.h"
#include "AI/cStoreItemAgent.h"
#include "AI/cIdleAgent.h"
#include "AI/cReloadAgent.h"
#include "AI/cPrimaryFireAgent.h"
#include "AI/cSecondaryFireAgent.h"
#include "AI/cThrowAgent.h"
#include "AI/cAmbientAnimAgent.h"
#include "AI/cUpperBodyAnimateAndFaceAgent.h"
#include "AI/cPickUpItemAgent.h"
#include "AI/cPickUpAgent.h"
#include "AI/cDropAgent.h"
#include "AI/cCrouchAgent.h"
#include "AI/cUncrouchAgent.h"
#include "AI/cExitVehicleAgent.h"
#include "AI/cEnterVehicleAgent.h"
#include "AI/cChaseAndReloadAgent.h"
#include "AI/cInterceptAgent.h"
#include "AI/cMoveAgent.h"
#include "AI/cMoveAndFaceAgent.h"
#include "AI/cMoveAndPrimaryFireAgent.h"
#include "AI/cBackAwayAgent.h"
#include "AI/cDodgeAgent.h"
#include "AI/cMoveAndReloadAgent.h"
#include "AI/cUpperBodyAnimateAndMoveAgent.h"
#include "AI/cChaseAndPrimaryFireAgent.h"
#include "AI/cFaceAndPrimaryFireAgent.h"
#include "AI/cIntelliFleeAgent.h"
#include "AI/cWanderFleeAgent.h"
#include "AI/cFollowAgent.h"
#include "AI/cBrakeAgent.h"
#include "AI/cProtectAgent.h"
#include "AI/cReactionAgent.h"
#include "AI/cSafeDistancePrimaryFireAgent.h"
#include "AI/cSimpleDrivingAvoidanceAgent.h"
#include "AI/cAmbientTrafficDrivingAgent.h"
#include "AI/cChaseDrivingAgent.h"
#include "AI/cHeliAlignForPickupAgent.h"
#include "Vehicle/cHelicopter.h"
#include "VEHICLE_CONTROL/cHelicopterController.h"
#include "AI/cCoverAgent.h"
#include "AI/cInvestigateAgent.h"
#include "AI/cCircleAgent.h"
#include "AI/cCloseAttackAgent.h"
#include "AI/cObjectInstigatorEvent.h"
#include "AI/cDamageTakenEvent.h"
#include "AI/cDiedEvent.h"
#include "AI/cTouchedGrenadeEvent.h"
#include "AI/cTouchedEvent.h"
#include "AI/cInterestingObjectBasicReactionEvent.h"
#include "AI/cInterestingObjectEvent.h"
#include "AI/cTargetedEvent.h"
#include "AI/cEjectedFromVehicleEvent.h"
#include "AI/cSetOnFireEvent.h"
#include "AI/cEndFireEvent.h"
#include "AI/cCarriedObjectLostEvent.h"
#include "AI/cEquipmentLostEvent.h"
#include "AI/cMovementTypeScriptRegistration.h"
#include "AI/cPerceptionOptionsScriptRegistration.h"
#include "AI/cStateScriptRegistration.h"
#include "AI/cAttackStateScriptRegistration.h"
#include "AI/cFaceTargetScriptRegistration.h"
#include "rws/classfactory.h"
#include "fun_runtime/retval.h"
#include "fun_runtime/maths.h"
#include "fun_runtime/randgen.h"
#include "cd2/memory.h"
#include "lua/lua.h"
#include <new>

namespace CHARACTER
{
    // CD2 0x823F0360: RuffKing's cCharacterInterface::RetHeadingDirection, folded into this object.
    Fun_Runtime::Vec3 cCharacterInterface::RetHeadingDirection()
    {
        Fun_Runtime::Vec3 direction(Fun_Runtime::XAxis);
        direction = Ext_82297EE8(static_cast<cCharacter *>(m_pCharacter)->RetHeadingValue());
        return direction;
    }
}

namespace AI
{
    const Fun_Runtime::cClass &cCharacterEntityIF::RetClass() const
    {
        return *ms_pcCharacterEntityIFClass;
    }

    bool cCharacterEntityIF::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCharacterEntityIFClass->IsA(c);
    }

    bool cCharacterEntityIF::IsInViewCone(Fun_Runtime::cScriptHost *object)
    {
        return m_pAIEntity->IsInViewCone(object);
    }
}

namespace Fun_Runtime
{
    // CD2 0x823ECDF0.
    template <>
    void cScriptTypeRegistrar<AI::cCharacterEntityIF>::RegisterMethods()
    {
        m_lMethods.push_back(CreateScriptMethod("Idle", &AI::cCharacterEntityIF::Idle));
        m_lMethods.push_back(CreateScriptMethod("MoveTo", &AI::cCharacterEntityIF::MoveTo));
        m_lMethods.push_back(CreateScriptMethod("MoveToAndEnterVehicle",
            &AI::cCharacterEntityIF::MoveToAndEnterVehicle));
        m_lMethods.push_back(CreateScriptMethod("MoveToAndPickUpItem", &AI::cCharacterEntityIF::MoveToAndPickUpItem));
        m_lMethods.push_back(CreateScriptMethod("MoveAndFace", &AI::cCharacterEntityIF::MoveAndFace));
        m_lMethods.push_back(CreateScriptMethod("MoveAndReload", &AI::cCharacterEntityIF::MoveAndReload));
        m_lMethods.push_back(CreateScriptMethod("MoveAndPrimaryFire", &AI::cCharacterEntityIF::MoveAndPrimaryFire));
        m_lMethods.push_back(CreateScriptMethod("Follow", &AI::cCharacterEntityIF::Follow));
        m_lMethods.push_back(CreateScriptMethod("Flee", &AI::cCharacterEntityIF::Flee));
        m_lMethods.push_back(CreateScriptMethod("WanderFlee", &AI::cCharacterEntityIF::WanderFlee));
        m_lMethods.push_back(CreateScriptMethod("IntelliFlee", &AI::cCharacterEntityIF::IntelliFlee));
        m_lMethods.push_back(CreateScriptMethod("ResetIntelliFleeTimeout",
            &AI::cCharacterEntityIF::ResetIntelliFleeTimeout));
        m_lMethods.push_back(CreateScriptMethod("SetIntelliFleeUpperBodyAnim",
            &AI::cCharacterEntityIF::SetIntelliFleeUpperBodyAnim));
        m_lMethods.push_back(CreateScriptMethod("SetIntelliFleeLookBehindAnim",
            &AI::cCharacterEntityIF::SetIntelliFleeLookBehindAnim));
        m_lMethods.push_back(CreateScriptMethod("SetIntelliFleeCowerAnim",
            &AI::cCharacterEntityIF::SetIntelliFleeCowerAnim));
        m_lMethods.push_back(CreateScriptMethod("SetIntelliFleePanicAnim",
            &AI::cCharacterEntityIF::SetIntelliFleePanicAnim));
        m_lMethods.push_back(CreateScriptMethod("SetWanderFleeAvoidPosition",
            &AI::cCharacterEntityIF::SetWanderFleeAvoidPosition));
        m_lMethods.push_back(CreateScriptMethod("SetWanderFleeAvoidObject",
            &AI::cCharacterEntityIF::SetWanderFleeAvoidObject));
        m_lMethods.push_back(CreateScriptMethod("SetWanderFleeUpperBodyAnim",
            &AI::cCharacterEntityIF::SetWanderFleeUpperBodyAnim));
        m_lMethods.push_back(CreateScriptMethod("SetWanderFleeLookBehindAnim",
            &AI::cCharacterEntityIF::SetWanderFleeLookBehindAnim));
        m_lMethods.push_back(CreateScriptMethod("FaceAndPrimaryFire", &AI::cCharacterEntityIF::FaceAndPrimaryFire));
        m_lMethods.push_back(CreateScriptMethod("SafeDistancePrimaryFire",
            &AI::cCharacterEntityIF::SafeDistancePrimaryFire));
        m_lMethods.push_back(CreateScriptMethod("PrimaryFire", &AI::cCharacterEntityIF::PrimaryFire));
        m_lMethods.push_back(CreateScriptMethod("SecondaryFire", &AI::cCharacterEntityIF::SecondaryFire));
        m_lMethods.push_back(CreateScriptMethod("Throw", &AI::cCharacterEntityIF::Throw));
        m_lMethods.push_back(CreateScriptMethod("CloseAttack", &AI::cCharacterEntityIF::CloseAttack));
        m_lMethods.push_back(CreateScriptMethod("SetCloseAttackStandingAttack1Anim",
            &AI::cCharacterEntityIF::SetCloseAttackStandingAttack1Anim));
        m_lMethods.push_back(CreateScriptMethod("SetCloseAttackStandingAttack2Anim",
            &AI::cCharacterEntityIF::SetCloseAttackStandingAttack2Anim));
        m_lMethods.push_back(CreateScriptMethod("SetCloseAttackRunningAnimationIDs",
            &AI::cCharacterEntityIF::SetCloseAttackRunningAnimationIDs));
        m_lMethods.push_back(CreateScriptMethod("SetCloseAttackStompAnimationIDs",
            &AI::cCharacterEntityIF::SetCloseAttackStompAnimationIDs));
        m_lMethods.push_back(CreateScriptMethod("Circle", &AI::cCharacterEntityIF::Circle));
        m_lMethods.push_back(CreateScriptMethod("BackAway", &AI::cCharacterEntityIF::BackAway));
        m_lMethods.push_back(CreateScriptMethod("Dodge", &AI::cCharacterEntityIF::Dodge));
        m_lMethods.push_back(CreateScriptMethod("Panic", &AI::cCharacterEntityIF::Panic));
        m_lMethods.push_back(CreateScriptMethod("Face",
            static_cast<void (AI::cCharacterEntityIF::*)(float)>(&AI::cCharacterEntityIF::Face)));
        m_lMethods.push_back(CreateScriptMethod("Brake", &AI::cCharacterEntityIF::Brake));
        m_lMethods.push_back(CreateScriptMethod("SetAdditionalDriveParrams",
            &AI::cCharacterEntityIF::SetAdditionalDriveParrams));
        m_lMethods.push_back(CreateScriptMethod("SetDriveStyles", &AI::cCharacterEntityIF::SetDriveStyles));
        m_lMethods.push_back(CreateScriptMethod("IsTrafficClear", &AI::cCharacterEntityIF::IsTrafficClear));
        m_lMethods.push_back(CreateScriptMethod("Chase",
            static_cast<void (AI::cCharacterEntityIF::*)(bool, cScriptHost *, OldVec3, float)>(
                &AI::cCharacterEntityIF::Chase)));
        m_lMethods.push_back(CreateScriptMethod("ChaseAndPrimaryFire", &AI::cCharacterEntityIF::ChaseAndPrimaryFire));
        m_lMethods.push_back(CreateScriptMethod("ChaseAndReload", &AI::cCharacterEntityIF::ChaseAndReload));
        m_lMethods.push_back(CreateScriptMethod("Intercept", &AI::cCharacterEntityIF::Intercept));
        m_lMethods.push_back(CreateScriptMethod("Wander", &AI::cCharacterEntityIF::Wander));
        m_lMethods.push_back(CreateScriptMethod("UpperBodyAnimateAndFace",
            &AI::cCharacterEntityIF::UpperBodyAnimateAndFace));
        m_lMethods.push_back(CreateScriptMethod("UpperBodyAnimateAndMove",
            &AI::cCharacterEntityIF::UpperBodyAnimateAndMove));
        m_lMethods.push_back(CreateScriptMethod("IsVehicleOperable", &AI::cCharacterEntityIF::IsVehicleOperable));
        m_lMethods.push_back(CreateScriptMethod("SetScaledMovementSpeed",
            &AI::cCharacterEntityIF::SetScaledMovementSpeed));
        m_lMethods.push_back(CreateScriptMethod("SetMovementType", &AI::cCharacterEntityIF::SetMovementType));
        m_lMethods.push_back(CreateConstScriptMethod("RetMovementType", &AI::cCharacterEntityIF::RetMovementType));
        m_lMethods.push_back(CreateScriptMethod("StoreItem", &AI::cCharacterEntityIF::StoreItem));
        m_lMethods.push_back(CreateScriptMethod("EquipItem", &AI::cCharacterEntityIF::EquipItem));
        m_lMethods.push_back(CreateScriptMethod("PickUpItem", &AI::cCharacterEntityIF::PickUpItem));
        m_lMethods.push_back(CreateScriptMethod("PickUp", &AI::cCharacterEntityIF::PickUp));
        m_lMethods.push_back(CreateScriptMethod("Drop", &AI::cCharacterEntityIF::Drop));
        m_lMethods.push_back(CreateScriptMethod("Crouch", &AI::cCharacterEntityIF::Crouch));
        m_lMethods.push_back(CreateScriptMethod("Uncrouch", &AI::cCharacterEntityIF::Uncrouch));
        m_lMethods.push_back(CreateScriptMethod("EnterVehicle", &AI::cCharacterEntityIF::EnterVehicle));
        m_lMethods.push_back(CreateScriptMethod("ExitVehicle", &AI::cCharacterEntityIF::ExitVehicle));
        m_lMethods.push_back(CreateScriptMethod("ProtectPosition", &AI::cCharacterEntityIF::ProtectPosition));
        m_lMethods.push_back(CreateScriptMethod("ProtectObject", &AI::cCharacterEntityIF::ProtectObject));
        m_lMethods.push_back(CreateScriptMethod("Reload", &AI::cCharacterEntityIF::Reload));
        m_lMethods.push_back(CreateScriptMethod("DropImmediately", &AI::cCharacterEntityIF::DropImmediately));
        m_lMethods.push_back(CreateScriptMethod("ExitVehicleImmediately",
            &AI::cCharacterEntityIF::ExitVehicleImmediately));
        m_lMethods.push_back(CreateScriptMethod("CrouchImmediately", &AI::cCharacterEntityIF::CrouchImmediately));
        m_lMethods.push_back(CreateScriptMethod("UncrouchImmediately", &AI::cCharacterEntityIF::UncrouchImmediately));
        m_lMethods.push_back(CreateScriptMethod("IsTryingToCrouch", &AI::cCharacterEntityIF::IsTryingToCrouch));
        m_lMethods.push_back(CreateScriptMethod("SetAiming", &AI::cCharacterEntityIF::SetAiming));
        m_lMethods.push_back(CreateScriptMethod("RetTargetInfo", &AI::cCharacterEntityIF::RetTargetInfo));
        m_lMethods.push_back(CreateScriptMethod("ClearBrainState", &AI::cCharacterEntityIF::ClearBrainState));
        m_lMethods.push_back(CreateConstScriptMethod("RetHeadDirection", &AI::cCharacterEntityIF::RetHeadDirection));
        m_lMethods.push_back(CreateScriptMethod("RetHeadingDirection", &AI::cCharacterEntityIF::RetHeadingDirection));
        m_lMethods.push_back(CreateConstScriptMethod("RetEyePosition", &AI::cCharacterEntityIF::RetEyePosition));
        m_lMethods.push_back(CreateConstScriptMethod("RetViewingAngle", &AI::cCharacterEntityIF::RetViewingAngle));
        m_lMethods.push_back(CreateConstScriptMethod("RetViewingDistance",
            &AI::cCharacterEntityIF::RetViewingDistance));
        m_lMethods.push_back(CreateConstScriptMethod("RetThreatObjectViewingDistance",
            &AI::cCharacterEntityIF::RetThreatObjectViewingDistance));
        m_lMethods.push_back(CreateConstScriptMethod("RetHearingAcuteness",
            &AI::cCharacterEntityIF::RetHearingAcuteness));
        m_lMethods.push_back(CreateScriptMethod("SetViewingAngle", &AI::cCharacterEntityIF::SetViewingAngle));
        m_lMethods.push_back(CreateScriptMethod("SetViewingDistance", &AI::cCharacterEntityIF::SetViewingDistance));
        m_lMethods.push_back(CreateScriptMethod("SetPlayerViewingDistance",
            &AI::cCharacterEntityIF::SetPlayerViewingDistance));
        m_lMethods.push_back(CreateScriptMethod("SetThreatObjectViewingDistance",
            &AI::cCharacterEntityIF::SetThreatObjectViewingDistance));
        m_lMethods.push_back(CreateScriptMethod("SetHearingAcuteness", &AI::cCharacterEntityIF::SetHearingAcuteness));
        m_lMethods.push_back(CreateScriptMethod("SetBulletSoundLODDeafnessEnabled",
            &AI::cCharacterEntityIF::SetBulletSoundLODDeafnessEnabled));
        m_lMethods.push_back(CreateScriptMethod("RetNearestVisibleEnemy",
            &AI::cCharacterEntityIF::RetNearestVisibleEnemy));
        m_lMethods.push_back(CreateScriptMethod("RetNearestCarriableObject",
            &AI::cCharacterEntityIF::RetNearestCarriableObject));
        m_lMethods.push_back(CreateScriptMethod("RetNearestObjectOfType",
            &AI::cCharacterEntityIF::RetNearestObjectOfType));
        m_lMethods.push_back(CreateScriptMethod("IsVisible",
            static_cast<bool (AI::cCharacterEntityIF::*)(cScriptHost *)>(&AI::cCharacterEntityIF::IsVisible)));
        m_lMethods.push_back(CreateScriptMethod("IsInViewCone", &AI::cCharacterEntityIF::IsInViewCone));
        m_lMethods.push_back(CreateScriptMethod("RetPosFromYaw", &AI::cCharacterEntityIF::RetPosFromYaw));
        m_lMethods.push_back(CreateScriptMethod("RetPosFromDirection", &AI::cCharacterEntityIF::RetPosFromDirection));
        m_lMethods.push_back(CreateScriptMethod("RetPosAwayFromObject", &AI::cCharacterEntityIF::RetPosAwayFromObject));
        m_lMethods.push_back(CreateScriptMethod("SetCharacterState", &AI::cCharacterEntityIF::SetCharacterState));
        m_lMethods.push_back(CreateScriptMethod("RetCharacterState", &AI::cCharacterEntityIF::RetCharacterState));
        m_lMethods.push_back(CreateScriptMethod("SetCharacterStateProfileFromID",
            &AI::cCharacterEntityIF::SetCharacterStateProfileFromID));
        m_lMethods.push_back(CreateScriptMethod("SetPerceptionOptions", &AI::cCharacterEntityIF::SetPerceptionOptions));
        m_lMethods.push_back(CreateScriptMethod("AddEquipment", &AI::cCharacterEntityIF::AddEquipment));
        m_lMethods.push_back(CreateScriptMethod("AddEquipmentDontEquip",
            &AI::cCharacterEntityIF::AddEquipmentDontEquip));
        m_lMethods.push_back(CreateScriptMethod("RetKiller", &AI::cCharacterEntityIF::RetKiller));
        m_lMethods.push_back(CreateConstScriptMethod("RetMaxAiToAiVisibilityLevel",
            &AI::cCharacterEntityIF::RetMaxAiToAiVisibilityLevel));
        m_lMethods.push_back(CreateScriptMethod("SetMaxAiToAiVisibilityLevel",
            &AI::cCharacterEntityIF::SetMaxAiToAiVisibilityLevel));
        m_lMethods.push_back(CreateScriptMethod("SetRooftopPoint", &AI::cCharacterEntityIF::SetRooftopPoint));
        m_lMethods.push_back(CreateScriptMethod("ClearRooftopPoint", &AI::cCharacterEntityIF::ClearRooftopPoint));
        m_lMethods.push_back(CreateScriptMethod("RetRooftopPoint", &AI::cCharacterEntityIF::RetRooftopPoint));
        m_lMethods.push_back(CreateScriptMethod("CanLeanOverWall", &AI::cCharacterEntityIF::CanLeanOverWall));
        m_lMethods.push_back(CreateScriptMethod("IsPointLocked", &AI::cCharacterEntityIF::IsPointLocked));
        m_lMethods.push_back(CreateScriptMethod("TeleportToNamedLocation",
            &AI::cCharacterEntityIF::TeleportToNamedLocation));
        m_lMethods.push_back(CreateScriptMethod("RetRadius", &AI::cCharacterEntityIF::RetRadius));
        m_lMethods.push_back(CreateScriptMethod("RetHeight", &AI::cCharacterEntityIF::RetHeight));
        m_lMethods.push_back(CreateScriptMethod("RetUpperbodyAnimationParams",
            &AI::cCharacterEntityIF::RetUpperbodyAnimationParams));
        m_lMethods.push_back(CreateScriptMethod("RetFullbodyAnimationParams",
            &AI::cCharacterEntityIF::RetFullbodyAnimationParams));
        m_lMethods.push_back(CreateScriptMethod("InflictHandToHandDamage",
            &AI::cCharacterEntityIF::InflictHandToHandDamage));
        m_lMethods.push_back(CreateScriptMethod("SetBreakTrafficLaws", &AI::cCharacterEntityIF::SetBreakTrafficLaws));
        m_lMethods.push_back(CreateConstScriptMethod("IsSpawnedByCrowdSystem",
            &AI::cCharacterEntityIF::IsSpawnedByCrowdSystem));
        m_lMethods.push_back(CreateScriptMethod("RetVehicleForJacking", &AI::cCharacterEntityIF::RetVehicleForJacking));
        m_lMethods.push_back(CreateScriptMethod("SetCheckTargetTooClose",
            &AI::cCharacterEntityIF::SetCheckTargetTooClose));
        m_lMethods.push_back(CreateScriptMethod("SetCheckTargetPathClear",
            &AI::cCharacterEntityIF::SetCheckTargetPathClear));
        m_lMethods.push_back(CreateScriptMethod("SetCheckTargetAreaClear",
            &AI::cCharacterEntityIF::SetCheckTargetAreaClear));
        m_lMethods.push_back(CreateScriptMethod("SetCheckTargetBlocked",
            &AI::cCharacterEntityIF::SetCheckTargetBlocked));
        m_lMethods.push_back(CreateConstScriptMethod("IsCheckingTargetTooClose",
            &AI::cCharacterEntityIF::IsCheckingTargetTooClose));
        m_lMethods.push_back(CreateConstScriptMethod("IsCheckingTargetPathClear",
            &AI::cCharacterEntityIF::IsCheckingTargetPathClear));
        m_lMethods.push_back(CreateConstScriptMethod("IsCheckingTargetAreaClear",
            &AI::cCharacterEntityIF::IsCheckingTargetAreaClear));
        m_lMethods.push_back(CreateConstScriptMethod("IsCheckingTargetBlocked",
            &AI::cCharacterEntityIF::IsCheckingTargetBlocked));
    }
}

Fun_Runtime::cScriptTypeRegistrar<AI::cCharacterEntityIF> g_cCharacterEntityIF("cCharacterEntityIF", "cCharacterInterface");     // global at 0x838035CC

namespace AI
{
    // CD2 0x82F60D30 initializes the descriptor at 0x838035C0 through StaticCreateClass.
    const Fun_Runtime::cClass *cCharacterEntityIF::ms_pcCharacterEntityIFClass =
        &cCharacterEntityIF::StaticCreateClass();

    Fun_Runtime::cClass &cCharacterEntityIF::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cCharacterEntityIFClass =
            new Fun_Runtime::cClass(0x5F1, "cCharacterEntityIF", 0x540);
        return *cCharacterEntityIFClass;
    }

    RWS::CAttributeHandler *cCharacterEntityIF::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cCharacterEntityIFPrototype(packet);
    }

    RWS::CAttributeHandler *cCharacterEntityIF::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cCharacterEntityIF;
        return 0;
    }

    const Fun_Runtime::cScriptTypeRegistration *cCharacterEntityIF::RetScriptTypeRegistration() const
    {
        return &g_cCharacterEntityIF;
    }

    const char *cMovementTypeScriptRegistration::RetName() const
    {
        return "eMovementType";
    }

    const char *cPerceptionOptionsScriptRegistration::RetName() const
    {
        return "ePerceptionOptions";
    }

    const char *cFaceTargetScriptRegistration::RetName() const
    {
        return "eFaceTarget";
    }

    const char *cAttackStateScriptRegistration::RetName() const
    {
        return "eAttackState";
    }

    const char *cStateScriptRegistration::RetName() const
    {
        return "eState";
    }

    Anim::cAnimationParams *cCharacterEntityIF::RetUpperbodyAnimationParams()
    {
        return &m_upperbodyAnimationParams;
    }

    Anim::cAnimationParams *cCharacterEntityIF::RetFullbodyAnimationParams()
    {
        return &m_fullbodyAnimationParams;
    }

    unsigned char cCharacterEntityIF::RetMovementType() const
    {
        return static_cast<unsigned char>(m_nMovementType);
    }

    int cCharacterEntityIF::RetCharacterState()
    {
        return RetCharacter()->RetCharacterState();
    }

    Equip::cEquipment *cCharacterEntityIF::AddEquipment(const char *sProtoName)
    {
        return cCharacterInterface::AddEquipment(sProtoName, true, false, 0, false);
    }

    Equip::cEquipment *cCharacterEntityIF::AddEquipmentDontEquip(const char *sProtoName)
    {
        return cCharacterInterface::AddEquipment(sProtoName, false, false, 0, false);
    }

    int cCharacterEntityIF::RetMaxAiToAiVisibilityLevel() const
    {
        return m_nMaxAiToAiVisibilityLevel;
    }

    void cCharacterEntityIF::SetMaxAiToAiVisibilityLevel(int value)
    {
        m_nMaxAiToAiVisibilityLevel = value;
    }

    void cCharacterEntityIF::SetCheckTargetTooClose(bool value)
    {
        m_bCheckingTargetTooClose = value;
    }

    void cCharacterEntityIF::SetCheckTargetAreaClear(bool value)
    {
        m_bCheckingTargetAreaClear = value;
    }

    void cCharacterEntityIF::SetCheckTargetPathClear(bool value)
    {
        m_bCheckingTargetPathClear = value;
    }

    void cCharacterEntityIF::SetCheckTargetBlocked(bool value)
    {
        m_bCheckingTargetBlocked = value;
    }

    bool cCharacterEntityIF::IsCheckingTargetTooClose() const
    {
        return m_bCheckingTargetTooClose;
    }

    bool cCharacterEntityIF::IsCheckingTargetAreaClear() const
    {
        return m_bCheckingTargetAreaClear;
    }

    bool cCharacterEntityIF::IsCheckingTargetPathClear() const
    {
        return m_bCheckingTargetPathClear;
    }

    bool cCharacterEntityIF::IsCheckingTargetBlocked() const
    {
        return m_bCheckingTargetBlocked;
    }

    void cCharacterEntityIF::SetBulletSoundLODDeafnessEnabled(bool value)
    {
        m_bBulletSoundLODDeafnessEnabled = value;
    }

    const char *cCharacterEntityIF::RetClassName() const
    {
        return "cCharacterEntityIF";
    }

    const Fun_Runtime::Vec3 &cCharacterEntityIF::RetHeadDirection() const
    {
        return m_pAIEntity->m_vecHeadDirection;
    }

    const Fun_Runtime::Vec3 &cCharacterEntityIF::RetEyePosition() const
    {
        return m_pAIEntity->m_vecEyePosition;
    }

    float cCharacterEntityIF::RetViewingDistance() const
    {
        return m_pAIEntity->m_fViewingDistance;
    }

    float cCharacterEntityIF::RetThreatObjectViewingDistance() const
    {
        return m_pAIEntity->m_fThreatObjectViewingDistance;
    }

    float cCharacterEntityIF::RetHearingAcuteness() const
    {
        return m_pAIEntity->m_fHearingAcuteness;
    }

    bool cCharacterEntityIF::CanLeanOverWall(void *pRooftopPoint, Fun_Runtime::OldVec3 vPosition)
    {
        Fun_Runtime::Vec3 position;
        position.Set(vPosition.x, vPosition.y, vPosition.z);
        return Ext_823F4CA0(pRooftopPoint, position);
    }

    bool cCharacterEntityIF::IsSpawnedByCrowdSystem() const
    {
        const CHARACTER::cCharacter *character = RetCharacter();
        if (character)
        {
            const unsigned int v = character->m_nObjectID;
            return (0x30000 - (v & 0xFFFF0000)) == 0;
        }
        return 0;
    }

    float cCharacterEntityIF::RetViewingAngle() const
    {
        cCharacterEntity *t = m_pAIEntity;
        cCharacterEntityIF *owner = t->m_pOwner;
        Fun_Runtime::cSafeDeletable *safe = owner->m_pCharacter.m_pPtr;
        const CHARACTER::cCharacter *p = static_cast<const CHARACTER::cCharacter *>(safe);
        if ((p->RetActionManager().RetCharacterStateInfo().m_flags[1] & 0x40) != 0)
            return 180.0f;
        return t->m_fViewingAngle;
    }

    unsigned short cCoverAgent::RetAgentClassID()
    {
        return StaticAgentClassID();
    }

    unsigned short cInvestigateAgent::RetAgentClassID()
    {
        return StaticAgentClassID();
    }

    unsigned short cAmbientTrafficDrivingAgent::RetAgentClassID()
    {
        return StaticAgentClassID();
    }

    void cCharacterEntityIF::vf87()
    {
        m_pAIEntity->UnlockPoint(cCharacterEntity::kPL_CharacterEntity);
    }

    void cCharacterEntityIF::vf105()
    {
        cSimpleDrivingAvoidanceAgent *pAgent = m_pCharacterBrain->CreateAgent<cSimpleDrivingAvoidanceAgent>();
        if (m_pCharacterBrain->RetActiveAgent() == pAgent)
            pAgent->VehicleEnterPhysicalState();
    }

    void cCharacterEntityIF::vf106()
    {
        cSimpleDrivingAvoidanceAgent *pAgent = m_pCharacterBrain->CreateAgent<cSimpleDrivingAvoidanceAgent>();
        if (m_pCharacterBrain->RetActiveAgent() == pAgent)
            pAgent->VehicleLeavePhysicalState();
    }

    void cCharacterEntityIF::SetGameImportance(int nGI)
    {
        RetCharacter()->SetGameImportance(nGI);
        cCharacterInterface::SetGameImportance(nGI);
    }

    float cCharacterEntityIF::RetHeight()
    {
        return m_pAIEntity->m_attrHeight->GetHeight();
    }

    float cCharacterEntityIF::RetRadius()
    {
        return m_pAIEntity->m_attrWidth->GetWidth() * 0.5f;
    }

    void cCharacterEntityIF::SetPerceptionOptions(unsigned int nPerceptionOptions)
    {
        m_nPerceptionOptions = nPerceptionOptions;
    }

    void cCharacterEntityIF::SetViewingAngle(float fViewingAngle)
    {
        m_pAIEntity->SetViewingAngle(fViewingAngle);
    }

    void cCharacterEntityIF::SetViewingDistance(float fViewingDistance)
    {
        m_pAIEntity->m_fViewingDistance = fViewingDistance;
    }

    void cCharacterEntityIF::SetPlayerViewingDistance(float fViewingDistance)
    {
        m_pAIEntity->m_fPlayerViewingDistance = fViewingDistance;
    }

    void cCharacterEntityIF::SetThreatObjectViewingDistance(float fViewingDistance)
    {
        m_pAIEntity->m_fThreatObjectViewingDistance = fViewingDistance;
    }

    void cCharacterEntityIF::SetHearingAcuteness(float fHearingAcuteness)
    {
        m_pAIEntity->m_fHearingAcuteness = fHearingAcuteness;
    }

    // The direction of a heading given in degrees. The name is ours: CD2 expands it in RetPosFromYaw, where the vector that
    // Ext_82297EE8 returns shares its stack slot with the function's own local, as only a function's local does.
    inline Fun_Runtime::OldVec3 DirectionFromYaw(float fYaw)
    {
        Fun_Runtime::Vec3 vecDirection = CHARACTER::Ext_82297EE8(fYaw * 0.017453f);
        return Fun_Runtime::OldVec3(vecDirection.x, vecDirection.y, vecDirection.z);
    }

    Fun_Runtime::OldVec3 cCharacterEntityIF::RetPosFromYaw(float fDistance, float fYaw)
    {
        Fun_Runtime::OldVec3 vecDirection = DirectionFromYaw(fYaw);
        return RetPosFromDirection(fDistance, vecDirection);
    }

    Fun_Runtime::OldVec3 cCharacterEntityIF::RetPosFromDirection(float fDistance, Fun_Runtime::OldVec3 vecDirection)
    {
        Fun_Runtime::Vec3 vecOffset;
        vecOffset.Set(vecDirection.x, vecDirection.y, vecDirection.z);
        return RetPosition() + vecOffset * fDistance;
    }

    Fun_Runtime::OldVec3 cCharacterEntityIF::RetPosAwayFromObject(cGameBase *pObject)
    {
        Fun_Runtime::Vec3 vecAway = RetPosition() - pObject->RetPosition();
        return RetPosFromDirection(1.0f, Fun_Runtime::OldVec3(vecAway.x, vecAway.y, vecAway.z));
    }

    void cCharacterEntityIF::Idle()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cIdleAgent>());
    }

    void cCharacterEntityIF::Reload(float fTolerance)
    {
        cReloadAgent *pAgent = m_pCharacterBrain->CreateAgent<cReloadAgent>();
        pAgent->SetTolerance(fTolerance);
        SetActiveAgent(pAgent);
    }

    void cChaseDrivingAgent::ActivateAgent(cCharacterEntityIF *pNPC, cGameBase *pTarget)
    {
        Vehicle::cVehicle *pVehicle = pNPC->RetCharacter()->RetVehicle();
        if (pVehicle && pVehicle->RetDriver() == pNPC->RetCharacter()->RetAiPlayer()
            && pVehicle->RetPtrVehicleController())
        {
            cChaseDrivingAgent *pAgent = pNPC->RetCharacterBrain()->CreateAgent<cChaseDrivingAgent>();
            pAgent->SetTarget(pTarget);
            pAgent->SetFollowMode(true);
            pNPC->SetActiveAgent(pAgent);
        }
    }

    void cHeliAlignForPickupAgent::ActivateAgent(cCharacterEntityIF *pNPC, PHYSICS::cDynamicBody *pTarget)
    {
        if (pNPC->RetCharacter()->RetVehicle()
            && pNPC->RetCharacter()->RetVehicle()->IsA(*Vehicle::cHelicopter::ms_pcHelicopterClass))
        {
            Vehicle::cVehicle *pVehicle = pNPC->RetCharacter()->RetVehicle();
            if (pVehicle && pVehicle->RetDriver() == pNPC->RetCharacter()->RetAiPlayer()
                && pVehicle->RetPtrVehicleController())
            {
                cHeliAlignForPickupAgent *pAgent = pNPC->RetCharacterBrain()->CreateAgent<cHeliAlignForPickupAgent>();
                pNPC->SetActiveAgent(pAgent);
                pAgent->SetTarget(pTarget);
                pAgent->SetAlignmentVerticalOffset(0.0f);
            }
        }
    }

    void cCharacterEntityIF::MoveTo(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout,
        float fAcceptableDistance)
    {
        cMoveAgent *pAgent = m_pCharacterBrain->CreateAgent<cMoveAgent>();
        Fun_Runtime::Vec3 vecDestination;
        vecDestination.Set(vecPos.x, vecPos.y, vecPos.z);
        pAgent->SetDestination(vecDestination, true, false);
        pAgent->SetStuckTimeout(fStuckTimeout);
        pAgent->SetUsePrecision(bUsePrecision);
        pAgent->SetAcceptableReachedDestinationDistance(fAcceptableDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::MoveAndFace(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout,
        float fAcceptableDistance)
    {
        cMoveAndFaceAgent *pAgent = m_pCharacterBrain->CreateAgent<cMoveAndFaceAgent>();
        Fun_Runtime::Vec3 vecDestination;
        vecDestination.Set(vecPos.x, vecPos.y, vecPos.z);
        pAgent->SetDestination(vecDestination, true, false);
        pAgent->SetStuckTimeout(fStuckTimeout);
        pAgent->SetUsePrecision(bUsePrecision);
        pAgent->SetAcceptableReachedDestinationDistance(fAcceptableDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::MoveAndReload(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout,
        float fAcceptableDistance)
    {
        cMoveAndReloadAgent *pAgent = m_pCharacterBrain->CreateAgent<cMoveAndReloadAgent>();
        Fun_Runtime::Vec3 vecDestination;
        vecDestination.Set(vecPos.x, vecPos.y, vecPos.z);
        pAgent->SetDestination(vecDestination, true, false);
        pAgent->SetStuckTimeout(fStuckTimeout);
        pAgent->SetUsePrecision(bUsePrecision);
        pAgent->SetAcceptableReachedDestinationDistance(fAcceptableDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::MoveAndPrimaryFire(Fun_Runtime::OldVec3 vecPos, float fSuppressingFireTime,
        bool bFaceTargetWhenNotFiring, bool bUsePrecision, float fStuckTimeout, float fAcceptableDistance)
    {
        cMoveAndPrimaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cMoveAndPrimaryFireAgent>();
        Fun_Runtime::Vec3 vecDestination;
        vecDestination.Set(vecPos.x, vecPos.y, vecPos.z);
        pAgent->SetDestination(vecDestination, true, false);
        pAgent->SetSurpressingFireTime(fSuppressingFireTime);
        pAgent->SetFaceTargetWhenNotFiring(bFaceTargetWhenNotFiring);
        pAgent->SetStuckTimeout(fStuckTimeout);
        pAgent->SetUsePrecision(bUsePrecision);
        pAgent->SetAcceptableReachedDestinationDistance(fAcceptableDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Follow(float fMinDistance, float fMaxDistance)
    {
        cFollowAgent *pAgent = m_pCharacterBrain->CreateAgent<cFollowAgent>();
        pAgent->SetDistances(fMinDistance, fMaxDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::IntelliFlee(float fDistance0, float fDistance1, float fValue2, float fTimeout)
    {
        cIntelliFleeAgent *pAgent = m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>();
        pAgent->SetIntelliFleeParams(fDistance0, fDistance1, fValue2, fTimeout);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::ResetIntelliFleeTimeout()
    {
        m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>()->ResetTimeout();
    }

    void cCharacterEntityIF::SetIntelliFleeUpperBodyAnim(bool bUse, int nAnimID)
    {
        m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>()->SetUpperBodyAnim(bUse, nAnimID);
    }

    void cCharacterEntityIF::SetIntelliFleeLookBehindAnim(bool bUse, int nLookAnimID, int nTurnAnimID, float fMinTime,
        float fMaxTime)
    {
        m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>()->SetLookBehindAnim(bUse, nLookAnimID, nTurnAnimID, fMinTime,
            fMaxTime);
    }

    void cCharacterEntityIF::SetIntelliFleeCowerAnim(int nStartAnimID, int nLoopAnimID, int nEndAnimID)
    {
        m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>()->SetCowerAnims(nStartAnimID, nLoopAnimID, nEndAnimID);
    }

    void cCharacterEntityIF::SetIntelliFleePanicAnim(int nAnimID)
    {
        m_pCharacterBrain->CreateAgent<cIntelliFleeAgent>()->SetPanicAnim(nAnimID);
    }

    void cCharacterEntityIF::SetWanderFleeAvoidPosition(Fun_Runtime::Vec3 vPosition)
    {
        m_pCharacterBrain->CreateAgent<cWanderFleeAgent>()->SetAvoidPosition(vPosition);
    }

    void cCharacterEntityIF::SetWanderFleeAvoidObject(cGameBase *pObject)
    {
        m_pCharacterBrain->CreateAgent<cWanderFleeAgent>()->SetAvoidObject(pObject);
    }

    void cCharacterEntityIF::SetWanderFleeUpperBodyAnim(bool bUse, int nAnimID)
    {
        m_pCharacterBrain->CreateAgent<cWanderFleeAgent>()->SetUpperBodyAnim(bUse, nAnimID);
    }

    void cCharacterEntityIF::SetWanderFleeLookBehindAnim(bool bUse, int nLookAnimID, int nTurnAnimID, float fMinTime,
        float fMaxTime)
    {
        m_pCharacterBrain->CreateAgent<cWanderFleeAgent>()->SetLookBehindAnim(bUse, nLookAnimID, nTurnAnimID, fMinTime,
            fMaxTime);
    }

    void cCharacterEntityIF::FaceAndPrimaryFire(float fSuppressingFireTime, float fTolerance, float fFirePauseTime,
        float fMinTargetDistance, float fMaxTargetDistance)
    {
        cFaceAndPrimaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cFaceAndPrimaryFireAgent>();
        pAgent->SetSurpressingFireTime(fSuppressingFireTime);
        pAgent->SetTolerance(fTolerance);
        pAgent->SetFirePauseTime(fFirePauseTime);
        pAgent->SetEnemyDistances(fMinTargetDistance, fMaxTargetDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Reaction(const Fun_Runtime::Vec3 &vReactionPos, char nReaction, unsigned int nReactionFlags,
        float fReactionChance, Fun_Runtime::Vec3 *pReactionSourceVelo)
    {
        cReactionAgent *pAgent = m_pCharacterBrain->CreateAgent<cReactionAgent>();
        if (pReactionSourceVelo)
            pAgent->SetReactionSourceVelocity(*pReactionSourceVelo);
        pAgent->SetReactionPos(vReactionPos);
        pAgent->SetReaction(nReaction);
        pAgent->SetReactionFlags(nReactionFlags);
        SetActiveAgent(pAgent);
        pAgent->SetReactionChance(fReactionChance);
    }

    void cCharacterEntityIF::SafeDistancePrimaryFire(Fun_Runtime::cScriptHost *, float fDistance, bool bFiringEnabled,
        bool bFaceTargetWhenNotFiring, float fFirePauseTime)
    {
        cSafeDistancePrimaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cSafeDistancePrimaryFireAgent>();
        pAgent->SetFirePauseTime(fFirePauseTime);
        pAgent->SetDistance(fDistance);
        pAgent->SetFiringEnabled(bFiringEnabled);
        pAgent->SetFaceTargetWhenNotFiring(bFaceTargetWhenNotFiring);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::PrimaryFire(float fTolerance)
    {
        cPrimaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cPrimaryFireAgent>();
        pAgent->SetTolerance(fTolerance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::SecondaryFire(float fTolerance)
    {
        cSecondaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cSecondaryFireAgent>();
        pAgent->SetTolerance(fTolerance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Throw(float fTolerance)
    {
        cThrowAgent *pAgent = m_pCharacterBrain->CreateAgent<cThrowAgent>();
        pAgent->SetTolerance(fTolerance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Wander(bool bRequestUpdate)
    {
        cPedestrianWanderAgent *pAgent = m_pCharacterBrain->CreateAgent<cPedestrianWanderAgent>();
        SetActiveAgent(pAgent);
        if (bRequestUpdate)
            pAgent->vf21(m_n4F8, m_n500, false, Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0, false);
    }

    void cCharacterEntityIF::ApplyFullBodyAnimation()
    {
        CHARACTER::cCharacter *pCharacter = RetCharacter();
        pCharacter->RetActionManager().ApplyFullBodyParams(m_fullbodyAnimationParams);
    }

    void cCharacterEntityIF::ApplyUpperBodyAnimation()
    {
        CHARACTER::cCharacter *pCharacter = RetCharacter();
        pCharacter->RetActionManager().ApplyUpperBodyParams(m_upperbodyAnimationParams);
    }

    void cCharacterEntityIF::UpperBodyAnimateAndFace()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cUpperBodyAnimateAndFaceAgent>());
    }

    void cCharacterEntityIF::UpperBodyAnimateAndMove(Fun_Runtime::OldVec3 vecPos)
    {
        cUpperBodyAnimateAndMoveAgent *pAgent = m_pCharacterBrain->CreateAgent<cUpperBodyAnimateAndMoveAgent>();
        Fun_Runtime::Vec3 vecDestination;
        vecDestination.Set(vecPos.x, vecPos.y, vecPos.z);
        pAgent->SetDestination(vecDestination, true, false);
        SetActiveAgent(pAgent);
    }

    // The value at x on the line from (x0, y0) to (x1, y1), held at the end values outside it. CD2 expands it in
    // SetScaledMovementSpeed; the name is ours.
    inline float InterpolateClamped(float x, float x0, float x1, float y0, float y1)
    {
        if (x < x1 && x > x0)
            return (x - x0) / (x1 - x0) * (y1 - y0) + y0;
        if (x >= x1)
            return y1;
        return y0;
    }

    void cCharacterEntityIF::SetScaledMovementSpeed(float fNearDistance, float fFarDistance, float fVariation)
    {
        RetCharacter()->RetMinWalkSpeed();  // CD2 makes this call, too, and drops its result
        float fMaxWalkSpeed = RetCharacter()->RetMaxWalkSpeed();
        float fMinRunSpeed = RetCharacter()->RetMinRunSpeed();
        float fMaxRunSpeed = RetCharacter()->RetMaxRunSpeed();
        float fMinSprintSpeed = RetCharacter()->RetMinSprintSpeed();
        float fMaxSprintSpeed = RetCharacter()->RetMaxSprintSpeed();

        float fMinDistance = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        float fMaxDistance;
        float fMinSpeed;
        float fMaxSpeed;
        float fDistance = sqrtf(RetTargetInfo()->RetDistanceSq());
        if (fDistance < fNearDistance)
        {
            fMaxDistance = fNearDistance;
            fMinSpeed = fMaxWalkSpeed + (fMinRunSpeed - fMaxWalkSpeed) * 0.35f;
            fMaxSpeed = fMaxWalkSpeed + (fMinRunSpeed - fMaxWalkSpeed) * 0.55f;
        }
        else if (fDistance < fFarDistance)
        {
            fMinDistance = fNearDistance;
            fMaxDistance = fFarDistance;
            fMinSpeed = fMinRunSpeed;
            fMaxSpeed = fMinSprintSpeed;
        }
        else
        {
            fMinDistance = fNearDistance;
            fMaxDistance = fFarDistance;
            fMinSpeed = fMinSprintSpeed;
            fMaxSpeed = fMaxSprintSpeed;
        }

        float fSpeed = InterpolateClamped(fDistance, fMinDistance, fMaxDistance, fMinSpeed, fMaxSpeed);
        fSpeed += Fun_Runtime::g_RandGen.FRand(-fVariation, fVariation);
        fSpeed = Fun_Runtime::fMin(Fun_Runtime::fMax(fSpeed, fMinSpeed), fMaxSpeed);
        if (fSpeed < fMinRunSpeed)
            m_nMovementType = 1;
        else if (fSpeed <= fMaxRunSpeed)
            m_nMovementType = 2;
        else
            m_nMovementType = 3;
        SetMovementSpeed(fSpeed);
    }

    void cCharacterEntityIF::ActivateAmbientAnimAgent(const Fun_Runtime::cVectorip<cAnimParams *, 10> &aParams)
    {
        cAmbientAnimAgent *pAgent = m_pCharacterBrain->CreateAgent<cAmbientAnimAgent>();
        pAgent->SetAnimParams(aParams);
        pAgent->SetFlags(0x50);
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cAmbientAnimAgent>());
    }

    void cCharacterEntityIF::SetCharacterState(int nState)
    {
        if (RetCharacter()->RetCharacterState() != nState)
            RetCharacter()->SetCharacterState(nState);
        SetMovementType(static_cast<unsigned char>(m_nMovementType));
    }

    void cCharacterEntityIF::SetCharacterStateProfileFromID(int profile)
    {
        RetCharacter()->SetCharacterStateProfileFromIndex(profile);
    }

    void cCharacterEntityIF::StoreItem()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cStoreItemAgent>());
    }

    void cCharacterEntityIF::PickUpItem()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cPickUpItemAgent>());
    }

    void cCharacterEntityIF::PickUp()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cPickUpAgent>());
    }

    void cCharacterEntityIF::Drop()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cDropAgent>());
    }

    void cCharacterEntityIF::Crouch()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cCrouchAgent>());
    }

    void cCharacterEntityIF::Uncrouch()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cUncrouchAgent>());
    }

    void cCoverAgent::ActivateAgent(cCharacterEntityIF *pNPC, cCoverPoint *pCoverPoint)
    {
        cCoverAgent *pAgent = pNPC->RetCharacterBrain()->CreateAgent<cCoverAgent>();
        pAgent->SetCoverPoint(pCoverPoint);
        pAgent->SetTolerance(1.0f);
        pNPC->SetActiveAgent(pAgent);
    }

    void cCoverAgent::SetCoverAttributes(cCharacterEntityIF *pNPC, const unsigned short &nMinGrenade,
        const unsigned short &nMaxGrenade, const unsigned short &nMinLookOut, const unsigned short &nMaxLookOut)
    {
        cCoverAgent *pAgent = pNPC->RetCharacterBrain()->CreateAgent<cCoverAgent>();
        pAgent->m_nMinGrenade = nMinGrenade;
        pAgent->m_nMaxGrenade = nMaxGrenade;
        pAgent->m_nMinLookOut = nMinLookOut;
        pAgent->m_nMaxLookOut = nMaxLookOut;
    }

    void cCharacterEntityIF::EnterVehicle(Vehicle::cVehicle *pVehicle, int nSeatID)
    {
        cEnterVehicleAgent *pAgent = m_pCharacterBrain->CreateAgent<cEnterVehicleAgent>();
        pAgent->SetTargetVehicle(pVehicle, nSeatID);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::ExitVehicle()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cExitVehicleAgent>());
    }

    void cCharacterEntityIF::CloseAttack(float fTime)
    {
        cCloseAttackAgent *pAgent = m_pCharacterBrain->CreateAgent<cCloseAttackAgent>();
        pAgent->SetCloseAttackTime(fTime);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::SetCloseAttackStandingAttack1Anim(int nAnimID, float fDistance, float fTime)
    {
        cCloseAttackAgent *pAgent = m_pCharacterBrain->CreateAgent<cCloseAttackAgent>();
        pAgent->m_afStandingAttackDistances[0] = fDistance;
        pAgent->m_standingAttack1.m_nAnimID = nAnimID;
        pAgent->m_afStandingAttackTimes[0] = fTime;
        pAgent->m_standingAttack1.SetBit7(false);
        pAgent->m_standingAttack1.SetHoldAnimEnd(true);
        pAgent->m_standingAttack1.SetBlockInterrupts(false);
        pAgent->m_standingAttack1.m_fPlayBackRate = 0.1f;
        pAgent->m_standingAttack1.m_fBlendInTime = 0.1f;
        pAgent->m_standingAttack1.SetSync(true);
        pAgent->m_standingAttack1.SetPlayAfterInteruption(false);
    }

    void cCharacterEntityIF::SetCloseAttackStandingAttack2Anim(int nAnimID, float fDistance, float fTime)
    {
        cCloseAttackAgent *pAgent = m_pCharacterBrain->CreateAgent<cCloseAttackAgent>();
        pAgent->m_afStandingAttackDistances[1] = fDistance;
        pAgent->m_standingAttack2.m_nAnimID = nAnimID;
        pAgent->m_afStandingAttackTimes[1] = fTime;
        pAgent->m_standingAttack2.SetBit7(false);
        pAgent->m_standingAttack2.SetHoldAnimEnd(true);
        pAgent->m_standingAttack2.SetBlockInterrupts(false);
        pAgent->m_standingAttack2.m_fPlayBackRate = 0.1f;
        pAgent->m_standingAttack2.m_fBlendInTime = 0.1f;
        pAgent->m_standingAttack2.SetSync(true);
        pAgent->m_standingAttack2.SetPlayAfterInteruption(false);
    }

    void cCharacterEntityIF::SetCloseAttackRunningAnimationIDs(int nAnimID, float fDistance, float fTime)
    {
        cCloseAttackAgent *pAgent = m_pCharacterBrain->CreateAgent<cCloseAttackAgent>();
        pAgent->m_afStandingAttackDistances[2] = fDistance;
        pAgent->m_runningAnimations.m_nAnimID = nAnimID;
        pAgent->m_afStandingAttackTimes[2] = fTime;
        pAgent->m_runningAnimations.SetBit7(false);
        pAgent->m_runningAnimations.SetHoldAnimEnd(true);
        pAgent->m_runningAnimations.SetBlockInterrupts(false);
        pAgent->m_runningAnimations.m_fPlayBackRate = 0.1f;
        pAgent->m_runningAnimations.m_fBlendInTime = 0.1f;
        pAgent->m_runningAnimations.SetSync(true);
        pAgent->m_runningAnimations.SetPlayAfterInteruption(false);
    }

    void cCharacterEntityIF::SetCloseAttackStompAnimationIDs(int nAnimID, float fDistance, float fTime)
    {
        cCloseAttackAgent *pAgent = m_pCharacterBrain->CreateAgent<cCloseAttackAgent>();
        pAgent->m_afStandingAttackDistances[3] = fDistance;
        pAgent->m_stompAnimations.m_nAnimID = nAnimID;
        pAgent->m_afStandingAttackTimes[3] = fTime;
        pAgent->m_stompAnimations.SetBit7(false);
        pAgent->m_stompAnimations.SetHoldAnimEnd(true);
        pAgent->m_stompAnimations.SetBlockInterrupts(false);
        pAgent->m_stompAnimations.m_fPlayBackRate = 0.1f;
        pAgent->m_stompAnimations.m_fBlendInTime = 0.1f;
        pAgent->m_stompAnimations.SetSync(true);
        pAgent->m_stompAnimations.SetPlayAfterInteruption(false);
    }

    void cCharacterEntityIF::ProtectPosition(float fRadius, Fun_Runtime::OldVec3 vPosition, float fSuppressingFireTime)
    {
        cProtectAgent *pAgent = m_pCharacterBrain->CreateAgent<cProtectAgent>();
        Fun_Runtime::Vec3 vecPosition;
        vecPosition.Set(vPosition.x, vPosition.y, vPosition.z);
        pAgent->SetProtectRadius(fRadius);
        pAgent->SetProtectPosition(vecPosition);
        pAgent->SetSurpressingFireTime(fSuppressingFireTime);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::ProtectObject(float fRadius, cGameBase *pObject, float fSuppressingFireTime)
    {
        cProtectAgent *pAgent = m_pCharacterBrain->CreateAgent<cProtectAgent>();
        pAgent->SetProtectRadius(fRadius);
        pAgent->SetProtectObject(pObject);
        pAgent->SetSurpressingFireTime(fSuppressingFireTime);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Circle(float fDistance, bool bAdjustMovement, bool bLockDirection, float fTimeout)
    {
        cCircleAgent *pAgent = m_pCharacterBrain->CreateAgent<cCircleAgent>();
        pAgent->SetDistance(fDistance);
        pAgent->SetAdjustMovement(bAdjustMovement);
        pAgent->SetStuckTimeout(fTimeout);
        pAgent->SetDirectionLocked(bLockDirection);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::BackAway(bool bAdjustMovement, float fSafeDistance, float fTooCloseDistance)
    {
        cBackAwayAgent *pAgent = m_pCharacterBrain->CreateAgent<cBackAwayAgent>();
        pAgent->SetAdjustMovement(bAdjustMovement);
        pAgent->SetSafeDistance(fSafeDistance);
        pAgent->SetTargetTooCloseDistance(fTooCloseDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Dodge(bool bFiringEnabled, bool bFaceTargetWhenNotFiring)
    {
        cDodgeAgent *pAgent = m_pCharacterBrain->CreateAgent<cDodgeAgent>();
        pAgent->SetFiringEnabled(bFiringEnabled);
        pAgent->SetFaceTargetWhenNotFiring(bFaceTargetWhenNotFiring);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Brake(bool bBrakeFlag, float fStopSpeed)
    {
        cBrakeAgent *pAgent = m_pCharacterBrain->CreateAgent<cBrakeAgent>();
        pAgent->SetBrake(bBrakeFlag, fStopSpeed);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Face(float fTolerance)
    {
        cFaceAgent *pAgent = m_pCharacterBrain->CreateAgent<cFaceAgent>();
        pAgent->SetTolerance(fTolerance);
        pAgent->SetFaceTarget();
        pAgent->SetTargetFacingEnabled(true);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Face(float fTolerance, const Fun_Runtime::OldVec3 &vPointToFace)
    {
        cFaceAgent *pAgent = m_pCharacterBrain->CreateAgent<cFaceAgent>();
        pAgent->SetTolerance(fTolerance);
        pAgent->SetFacePoint(vPointToFace);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::SetBreakTrafficLaws(bool value)
    {
        m_bBreakTrafficLaws = value;
    }

    bool cCharacterEntityIF::IsVehicleOperable(Vehicle::cVehicle *pVehicle)
    {
        if (pVehicle && pVehicle->IsAlive() && pVehicle->AllTyresInflated() && !pVehicle->IsUpsideDown())
            return true;
        return false;
    }

    void cCharacterEntityIF::Chase(bool bUseDefendedPosition, Fun_Runtime::cScriptHost *pDefendedObject,
        Fun_Runtime::OldVec3 vecDefendedPosition, float fRadius)
    {
        cChaseAgent *pAgent = m_pCharacterBrain->CreateAgent<cChaseAgent>();
        Fun_Runtime::Vec3 vecPosition;
        vecPosition.Set(vecDefendedPosition.x, vecDefendedPosition.y, vecDefendedPosition.z);
        pAgent->SetDefendedPosition(bUseDefendedPosition, pDefendedObject, vecPosition, fRadius);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::Chase()
    {
        cChaseAgent *pAgent = m_pCharacterBrain->CreateAgent<cChaseAgent>();
        // The shared zero vector goes in as it is: CD2 passes its own address, without a converting temporary.
        pAgent->SetDefendedPosition(false, 0, reinterpret_cast<const Fun_Runtime::Vec3 &>(Fun_Runtime::ZeroVec), 0.0f);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::ChaseAndPrimaryFire(float fSuppressingFireTime, bool bFaceTargetWhenNotFiring,
        float fAcceptableDistance, float fTargetTooFarDistance, Fun_Runtime::Vec3 vGuardPoint, float fGuardDistance)
    {
        cChaseAndPrimaryFireAgent *pAgent = m_pCharacterBrain->CreateAgent<cChaseAndPrimaryFireAgent>();
        pAgent->SetSurpressingFireTime(fSuppressingFireTime);
        pAgent->SetFaceTargetWhenNotFiring(bFaceTargetWhenNotFiring);
        pAgent->SetAcceptableReachedDestinationDistance(fAcceptableDistance);
        pAgent->SetTargetTooFarDistance(fTargetTooFarDistance);
        pAgent->SetGuardPointAndDistance(vGuardPoint, fGuardDistance);
        SetActiveAgent(pAgent);
    }

    void cCharacterEntityIF::ChaseAndReload()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cChaseAndReloadAgent>());
    }

    void cCharacterEntityIF::Intercept()
    {
        SetActiveAgent(m_pCharacterBrain->CreateAgent<cInterceptAgent>());
    }

    bool cCharacterEntityIF::ForceIntoVehicle(Vehicle::cVehicle *pVehicle, unsigned int nSeat)
    {
        m_pCharacterBrain->SetInVehicle(true);
        return cCharacterInterface::ForceIntoVehicle(pVehicle, nSeat);
    }

    bool cCharacterEntityIF::ForceOutOfVehicle()
    {
        m_pCharacterBrain->SetInVehicle(false);
        return RetCharacter()->RetActionManager().ForceOutOfVehicle();
    }

    void cCharacterEntityIF::DropImmediately()
    {
        m_pCharacterBrain->DropImmediately();
    }

    void cCharacterEntityIF::ExitVehicleImmediately()
    {
        m_pCharacterBrain->SetInVehicle(false);
    }

    void cCharacterEntityIF::CrouchImmediately()
    {
        m_pCharacterBrain->CrouchImmediately();
    }

    void cCharacterEntityIF::UncrouchImmediately()
    {
        m_pCharacterBrain->UncrouchImmediately();
    }

    bool cCharacterEntityIF::IsTryingToCrouch()
    {
        return m_pCharacterBrain->IsTryingToCrouch();
    }

    void cCharacterEntityIF::SetAiming(bool bAiming)
    {
        m_pCharacterBrain->SetAiming(bAiming);
    }

    void cCharacterEntityIF::SetActiveAgent(cAgent *pState)
    {
        m_pCharacterBrain->SetActiveAgent(pState);
    }

    void cCharacterEntityIF::ClearBrainState()
    {
        m_pCharacterBrain->ClearActiveAgent();
    }

    bool cCharacterEntityIF::IsAIEntityOwner(Kaim::CEntity *pEntity)
    {
        return pEntity == m_pAIEntity;
    }

    void cCharacterEntityIF::ClearRooftopPoint(bool bClear)
    {
        m_bRooftopPointSet = false;
        if (bClear)
            m_pRooftopPoint = 0;
    }

    void *cCharacterEntityIF::RetRooftopPoint()
    {
        return m_pRooftopPoint;
    }

    bool cCharacterEntityIF::IsPointLocked(Fun_Runtime::OldVec3 vPosition)
    {
        Fun_Runtime::Vec3 vecPosition;
        vecPosition.Set(vPosition.x, vPosition.y, vPosition.z);
        void *pTree = cAiManager::Instance()->m_pQueryTree;
        Kaim::CEntity *pSelf = m_pAIEntity;
        Kaim::CEntity **pCell = Ext_82C63D38(pTree, &vecPosition, g_830AF730 * g_830AF730);
        while (pCell)
        {
            if (*pCell != pSelf)
                return true;
            pCell = Ext_82C632E8(pTree);
        }
        return false;
    }

    bool cCharacterEntityIF::IsTargetBlocked(PHYSICS::cDynamicBody *pWeapon, cGameBase *pTarget,
        const Fun_Runtime::Vec3 &vecPos, const Fun_Runtime::Vec3 &vecTargetFocusPoint, Fun_Runtime::Vec3 &vecHitPosition,
        cGameBase *&pBlocker, unsigned char &nCollisionFilterIndex)
    {
        if (m_bCheckingTargetBlocked)
            return pWeapon->IsTargetBlocked(RetCharacter(), pTarget, vecPos, vecTargetFocusPoint, vecHitPosition, pBlocker,
                nCollisionFilterIndex);
        return false;
    }
}

namespace AI
{
    Fun_Runtime::RetVal cCharacterEntityIF::cCharacterEntityIFPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    cObjectInstigatorEvent::cObjectInstigatorEvent(Fun_Runtime::cScriptHost *source,
        cCharacterEntityIF *instigator, cNonGameBase *object)
        : cAIEvent(0x6B, source), m_pObject(object), m_pInstigator(instigator)
    {
    }

    const Fun_Runtime::cScriptTypeRegistration *cObjectInstigatorEvent::RetScriptTypeRegistration() const
    {
        return &g_cObjectApproachingEvent;
    }

    bool cObjectInstigatorEvent::IsValid()
    {
        return cAIEvent::IsValid() && m_pObject != 0;
    }

    cEjectedFromVehicleEvent::cEjectedFromVehicleEvent(Fun_Runtime::cScriptHost *pSource, cCharacterEntityIF *pEjector)
        : cAIEvent(0x2D, pSource), m_pEjector(pEjector)
    {
    }

    const Fun_Runtime::cScriptTypeRegistration *cEjectedFromVehicleEvent::RetScriptTypeRegistration() const
    {
        return &g_cEjectedFromVehicleEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cTargetedEvent::RetScriptTypeRegistration() const
    {
        return &g_cTargetedEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cInterestingObjectEvent::RetScriptTypeRegistration() const
    {
        return &g_cInterestingObjectEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cInterestingObjectBasicReactionEvent::RetScriptTypeRegistration() const
    {
        return &g_cInterestingObjectBasicReactionEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cDamageTakenEvent::RetScriptTypeRegistration() const
    {
        return &g_cDamageTakenEvent;
    }

    cDiedEvent::cDiedEvent(Fun_Runtime::cScriptHost *pSource, cCharacterEntityIF *pKiller, int eDamageLocationEnum)
        : cAIEvent(0xD, pSource), m_pKiller(pKiller), m_eDamageLocationEnum(eDamageLocationEnum)
    {
    }

    const Fun_Runtime::cScriptTypeRegistration *cDiedEvent::RetScriptTypeRegistration() const
    {
        return &g_cDiedEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cEquipmentLostEvent::RetScriptTypeRegistration() const
    {
        return &g_cEquipmentLostEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cCarriedObjectLostEvent::RetScriptTypeRegistration() const
    {
        return &g_cCarriedObjectLostEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cSetOnFireEvent::RetScriptTypeRegistration() const
    {
        return &g_cSetOnFireEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cEndFireEvent::RetScriptTypeRegistration() const
    {
        return &g_cEndFireEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cTouchedEvent::RetScriptTypeRegistration() const
    {
        return &g_cTouchedEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cTouchedGrenadeEvent::RetScriptTypeRegistration() const
    {
        return &g_cTouchedGrenadeEvent;
    }

    void cMovementTypeScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nNone");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nWalk");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nRun");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nSprint");
        lua_pushnumber(state, 3.0f);
        lua_settable(state, -3);
    }

    void cPerceptionOptionsScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nNone");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nEnemy");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nNeutral");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nFriendly");
        lua_pushnumber(state, 4.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nEnemyCorpse");
        lua_pushnumber(state, 8.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nNeutralCorpse");
        lua_pushnumber(state, 16.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nFriendlyCorpse");
        lua_pushnumber(state, 32.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nTarget");
        lua_pushnumber(state, 64.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nEverything");
        lua_pushnumber(state, 127.0f);
        lua_settable(state, -3);
    }

    // The angles behind eFaceTarget's values. CD2 has them in this order in this object's constants (0x820F7E50, just
    // before the "cCharacterEntityIF" string) and RegisterValues loads them as variables: with literals c2 bases the
    // four loads on 181.0f, with these on nAlways' 0.0f, as CD2 does. The names are ours.
    static const float fFACE_TARGET_UPPER_BODY = 30.0f;
    static const float fFACE_TARGET_NATURAL = 90.0f;
    static const float fFACE_TARGET_NEVER = 181.0f;

    void cFaceTargetScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nAlways");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nUpperBody");
        lua_pushnumber(state, fFACE_TARGET_UPPER_BODY);
        lua_settable(state, -3);
        lua_pushliteral(state, "nNatural");
        lua_pushnumber(state, fFACE_TARGET_NATURAL);
        lua_settable(state, -3);
        lua_pushliteral(state, "nNever");
        lua_pushnumber(state, fFACE_TARGET_NEVER);
        lua_settable(state, -3);
    }

    void cStateScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nNone");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nWander");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nRetreat");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
    }

    void cAttackStateScriptRegistration::RegisterValues(lua_State *state)
    {
        lua_pushliteral(state, "nNone");
        lua_pushnumber(state, 0.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nStandingAttack1");
        lua_pushnumber(state, 1.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nStandingAttack2");
        lua_pushnumber(state, 2.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nRunningAttack");
        lua_pushnumber(state, 3.0f);
        lua_settable(state, -3);
        lua_pushliteral(state, "nStompAttack");
        lua_pushnumber(state, 4.0f);
        lua_settable(state, -3);
    }

    static RWS::CClassFactory::CRegistrar cCharacterEntityIFRegistrar(
        "cCharacterEntityIF", cCharacterEntityIF::MakeNew, 0x540, false);

    // CD2 0x82F60D58: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cCharacterEntityIFcCharacterInterfaceInheritRegistrar(
        AI::cCharacterEntityIF::StaticCreateClass(), CHARACTER::cCharacterInterface::StaticCreateClass());

    // CD2 0x82F60E10: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cCharacterEntityIFSpawningRegistrar(
        cCharacterEntityIF::StaticCreateClass(), cCharacterEntityIF::SpawnFromPrototype);
    // CD2 0x82F60EB0 registers this four-byte enum object at 0x838035F0.
    static cMovementTypeScriptRegistration g_cMovementTypeScriptRegistration;

    // CD2 0x82F60EF8 registers the perception enum at 0x838035F4.
    static cPerceptionOptionsScriptRegistration g_cPerceptionOptionsScriptRegistration;

    // CD2 0x82F60F40 registers the facing enum at 0x838035F8.
    static cFaceTargetScriptRegistration g_cFaceTargetScriptRegistration;

    // CD2 0x82F60F88 registers the behavior-state enum at 0x838035FC.
    static cStateScriptRegistration g_cStateScriptRegistration;

    // CD2 0x82F60FD0 registers the attack-state enum at 0x83803600.
    static cAttackStateScriptRegistration g_cAttackStateScriptRegistration;

}
