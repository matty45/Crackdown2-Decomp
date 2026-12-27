// AI::cCharacterEntityIF (Crackdown 2): STAND-IN, sized to CD2. cClass(0x5F1, "cCharacterEntityIF", 0x540); its
// constructor 0x823EF240 calls cCharacterInterface's (0x8254EC78). Only the accessors below are modelled;
// storage outside their observed fields remains unknown. Accessor names are the script-method names CD2 registers them
// under (`cd2.py show <address>`, "name" lines), and each field is named after its accessor: 0x823EC160/0x823EC168
// (Ret/SetMaxAiToAiVisibilityLevel) read/write the word at 0x51C; 0x823EC1F8..0x823EC230 (SetCheckTarget... and
// IsCheckingTarget...) write/read the four bytes at 0x534..0x537; 0x823EC028 (SetBulletSoundLODDeafnessEnabled) writes
// the byte at 0x539; 0x823EC038 (RetMovementType) returns the low byte of the word at 0x50C. 0x823EBF90 / 0x823EBF88
// (RetUpperbodyAnimationParams / RetFullbodyAnimationParams) return the addresses of the regions at 0x480 and 0x4B0,
// whose types are not known (byte arrays here).
// 0x823EBF38 (returns "eMovementType") and its neighbours returning enum names are slot 1 of enum registrar vtables
// that static initializers install (0x823EBF38: 0x820FBF28); their metadata interfaces are modelled separately.
// The getters returning the AIE_* registrars (0x823EC368..0x823EC890) are slot 1 of the AIE event classes' own
// tables and stay open until those classes are modelled. g_cCharacterEntityIF is named after the type CD2 registers it as (see
// AI/cAiPlayer.h); RetScriptTypeRegistration (0x823EBF28, slot 1 of the cScriptHost table 0x820FBE9C) returns it.
// m_pAIEntity (0x504; RuffKing's name and type, at 0xF8 there): cAiPlayer::RetName (0x823EB508) returns its m_name, as
// RuffKing's cAiPlayer::RetName returns m_pAIEntity's; the accessors below read the entity's script-named fields
// (AI/cCharacterEntity.h).
#ifndef AI_CCHARACTERENTITYIF_H
#define AI_CCHARACTERENTITYIF_H

#include "CHARACTER/cCharacterInterface.h"
#include "Anim/cAnimationParams.h"
#include "AI/cCharacterEntity.h"
#include "AI/cCharacterBrain.h"
#include "AI/cAiTargetCache.h"
#include "AI/cAiManager.h"
#include "fun_runtime/vectorip.h"

namespace AI
{
    class cAnimParams;

    extern float g_830AF730;
    // CD2 helpers outside the scaffolded files: first cell within fRadiusSq of pPos, then the next cell.
    Kaim::CEntity **Ext_82C63D38(void *pTree, Fun_Runtime::Vec3 *pPos, float fRadiusSq);
    Kaim::CEntity **Ext_82C632E8(void *pTree);
    // CD2 0x823F4CA0: the point test CanLeanOverWall forwards to (still open; the name is ours). Called by character
    // code; the script wrapper passes the rooftop point (its position comes first) and the candidate position.
    bool Ext_823F4CA0(void *pRooftopPoint, Fun_Runtime::Vec3 const &vCandidate);

    class cCharacterEntityIF : public CHARACTER::cCharacterInterface
    {
    public:
        // Reference overloads; CD2's script wrapper 0x823F0638 calls 0x822F14D8 with a local timestamp. The object is
        // its script host: 0x822F14D8 compares it with this + 0x1C and tests its registered class at +0x14, and the
        // script invoke (0x823FBDB8, shared with IsInViewCone's) passes the host unconverted. The one-argument form is
        // in-class: nothing in CD2 calls its copy 0x823F0638, which exists for the script registration's address, and
        // cAiPlayer::IsSoundSuspicious (0x823EB278) expands it.
        bool IsVisible(Fun_Runtime::cScriptHost *pObject)
        {
            float visibilityDate;
            return IsVisible(pObject, visibilityDate);
        }
        bool IsVisible(Fun_Runtime::cScriptHost *, float &visibilityDate);
        // CD2 script name; forwards the reference character's profile-index setter.
        void SetCharacterStateProfileFromID(int);
        // CD2 script method "SetCharacterState" (0x823F32E8): forwards to the character's state setter when it differs.
        void SetCharacterState(int nState);
    private:
        unsigned char m_padC0[0x480 - 0xC0];
    protected:
        Anim::cAnimationParams m_upperbodyAnimationParams; // 0x480
        Anim::cAnimationParams m_fullbodyAnimationParams;  // 0x4B0
    public:
        // RuffKing's member (its +0xF0, after the interface base): the NPC behaviours test their host's target info at
        // +0x4E4 and pass +0x4E0 to the cache's ClearTarget (0x8244D038) and SetTarget (0x8225CE90).
        cAiTargetCache m_TargetCache;           // 0x4E0
    public:
        // CD2-only field (absent from RuffKing and Burn): the constructor 0x823EF240 installs a safe-pointer
        // vtable at 0x4E8 and clears its payload at 0x4F4. The script method "RetKiller" (0x823E77B0) returns it;
        // IsCorpseSuspicious reads it.
        Fun_Runtime::cSafeDeletablePointer<cCharacterEntityIF> m_pKiller; // 0x4E8
    protected:
        int m_n4F8;                             // 0x4F8..0x500: written by cAiPlayer's slot 125 (0x823E92B8);
        int m_n4FC;                             // nothing names them
        int m_n500;
        cCharacterEntity *m_pAIEntity;          // 0x504
        cCharacterBrain *m_pCharacterBrain;     // 0x508
        unsigned int m_nMovementType;
    private:
        unsigned char m_pad510[0x51C - 0x510];
    protected:
        int m_nMaxAiToAiVisibilityLevel;
    private:
        unsigned char m_pad520[0x524 - 0x520];
    protected:
        void *m_pRooftopPoint;                  // 0x524: RetRooftopPoint (0x823F4E78)
    private:
        unsigned char m_pad528[0x533 - 0x528];
    public:
        // Public: cChaseBehaviour::OnEnter stores it directly (0x824CE750), as RuffKing's does.
        unsigned char m_nPerceptionOptions;     // 0x533
    protected:
        bool m_bCheckingTargetTooClose;
        bool m_bCheckingTargetAreaClear;
        bool m_bCheckingTargetPathClear;
        bool m_bCheckingTargetBlocked;
    private:
        unsigned char m_bRooftopPointSet;      // 0x538: written by SetRooftopPoint/ClearRooftopPoint; name ours
    protected:
        bool m_bBulletSoundLODDeafnessEnabled;
        bool m_bBreakTrafficLaws;      // 0x53A
    private:
        unsigned char m_pad53B[0x540 - 0x53B];

    public:
        static const Fun_Runtime::cClass *ms_pcCharacterEntityIFClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 0x823EF240 is the no-argument constructor called by 0x823EBF10.
        cCharacterEntityIF();
        virtual ~cCharacterEntityIF();
        // RuffKing: cCharacterEntityIFPrototype : cCharacterInterface::cCharacterInterfacePrototype, 0x70 bytes. CD2's
        // MakeNew (0x823EBE90) allocates 0x70 bytes, calls cNonGameBasePrototype's constructor (0x82654118) with the
        // packet and installs the vtables 0x820FBEF4 (at 0) and 0x821327A4 (at 0x18, shared by every prototype).
        class cCharacterEntityIFPrototype : public CHARACTER::cCharacterInterface::cCharacterInterfacePrototype
        {
        public:
            // __forceinline: CD2 inlines the constructor chain into MakeNew (as cCharacterInterfacePrototype's).
            __forceinline cCharacterEntityIFPrototype(const RWS::CAttributePacket &packet)
                : CHARACTER::cCharacterInterface::cCharacterInterfacePrototype(packet) {}
            // CD2: cCharacterEntityIFPrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual Fun_Runtime::RetVal Init(RWS::CAttributePacket const &); // 5: 0x823F5050
        };
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Script methods; their shared invoke (0x8254FBC0) pushes the result as a script host without adjusting it, and
        // cAnimationParams starts with that base.
        Anim::cAnimationParams *RetUpperbodyAnimationParams();
        Anim::cAnimationParams *RetFullbodyAnimationParams();
        // Copy the prepared parameters into the character's live animation state and set the channel bit.
        // Names are ours; CD2 0x823F2D50 / 0x823F3080.
        void ApplyFullBodyAnimation();
        void ApplyUpperBodyAnimation();
        // CD2's NPCArmedBehaviour::OnDied (0x824A82C8) reads the host's brain at 0x508 and clears its active agent;
        // the accessor name is ours.
        cCharacterBrain *RetCharacterBrain() { return m_pCharacterBrain; }
        // RuffKing's accessor; CD2 inlines it (FreakBase's STATE updates read the entity at +0x504 directly).
        cCharacterEntity *RetAIEntity() { return m_pAIEntity; }
        void *RetRooftopPoint();
        void ClearRooftopPoint(bool bClear);
        // CD2 script method "IsPointLocked" (0x823F4E80): whether another AI entity owns this point.
        bool IsPointLocked(Fun_Runtime::OldVec3 vPosition);
        // CD2 script method "CanLeanOverWall" (0x823EC170): forwards the rooftop point, which the script holds as a
        // light userdata (invoke 0x823FC1B8), and the candidate position to the shared point test at 0x823F4CA0.
        // Parameter names are ours.
        bool CanLeanOverWall(void *pRooftopPoint, Fun_Runtime::OldVec3 vPosition);
        // CD2 0x823EC030 forwards to the owning AI entity's cone test.
        bool IsInViewCone(Fun_Runtime::cScriptHost *object);
        unsigned char RetMovementType() const;
        int RetCharacterState(); // CD2 script wrapper 0x823EC048 calls character slot 371.
        // CD2 script methods "AddEquipment" (0x823EC070) and "AddEquipmentDontEquip" (0x823EC0E8): the interface's
        // by-name AddEquipment, equipping or not.
        Equip::cEquipment *AddEquipment(const char *sProtoName);
        Equip::cEquipment *AddEquipmentDontEquip(const char *sProtoName);
        int RetMaxAiToAiVisibilityLevel() const;
        void SetMaxAiToAiVisibilityLevel(int value);
        void SetCheckTargetTooClose(bool value);
        void SetCheckTargetAreaClear(bool value);
        void SetCheckTargetPathClear(bool value);
        void SetCheckTargetBlocked(bool value);
        bool IsCheckingTargetTooClose() const;
        bool IsCheckingTargetAreaClear() const;
        bool IsCheckingTargetPathClear() const;
        bool IsCheckingTargetBlocked() const;
        // RuffKing's name and signature; CD2 0x823F4FD0 (its later flag word is a bool here).
        bool IsTargetBlocked(PHYSICS::cDynamicBody *pWeapon, cGameBase *pTarget, const Fun_Runtime::Vec3 &vecPos,
            const Fun_Runtime::Vec3 &vecTargetFocusPoint, Fun_Runtime::Vec3 &vecHitPosition, cGameBase *&pBlocker,
            unsigned char &nCollisionFilterIndex);
        void SetBulletSoundLODDeafnessEnabled(bool value);
        // CD2 0x823EBF28: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        virtual const char *RetClassName() const;
        // CD2 0x823EBE20 / 0x823EBE30: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        const Fun_Runtime::Vec3 &RetHeadDirection() const;
        const Fun_Runtime::Vec3 &RetEyePosition() const;
        float RetViewingDistance() const;
        float RetThreatObjectViewingDistance() const;
        float RetHearingAcuteness() const;
        bool IsSpawnedByCrowdSystem() const;
        float RetViewingAngle() const;
        float RetHeight();
        void SetPerceptionOptions(unsigned int nPerceptionOptions);
        void SetViewingDistance(float fViewingDistance);
        void SetPlayerViewingDistance(float fViewingDistance);
        void SetThreatObjectViewingDistance(float fViewingDistance);
        void SetHearingAcuteness(float fHearingAcuteness);
        void SetViewingAngle(float fViewingAngle);
        void SetBreakTrafficLaws(bool value);
        void DropImmediately();
        void ExitVehicleImmediately();
        void CrouchImmediately();
        void UncrouchImmediately();
        bool IsTryingToCrouch();
        void SetAiming(bool bAiming);
        // RuffKing's; CD2 0x823F4758 (97 callers) expands the brain's SetActiveAgent.
        void SetActiveAgent(cAgent *pState);
        // CD2 script methods: each makes the brain's agent of one type active (CreateAgent instances in this object).
        void Idle();
        void Reload(float fTolerance);
        // CD2 script methods with the parameters of RuffKing's cMoveAgent::ActivateAgent and cMoveAndFaceAgent's, but
        // the position by value as an OldVec3 (in r4/r5, as RuffKing's script method cProp::ForceSetVelocity takes it),
        // copied into a Vec3 as three floats.
        void MoveTo(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout, float fAcceptableDistance);
        void MoveAndPrimaryFire(Fun_Runtime::OldVec3 vecPos, float fSuppressingFireTime, bool bFaceTargetWhenNotFiring,
            bool bUsePrecision, float fStuckTimeout, float fAcceptableDistance);
        void MoveAndReload(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout,
            float fAcceptableDistance);
        void UpperBodyAnimateAndMove(Fun_Runtime::OldVec3 vecPos);
        // RuffKing's cFaceAndPrimaryFireAgent::ActivateAgent and cChaseAndPrimaryFireAgent's parameters.
        void FaceAndPrimaryFire(float fSuppressingFireTime, float fTolerance, float fFirePauseTime, float fMinTargetDistance,
            float fMaxTargetDistance);
        void ChaseAndPrimaryFire(float fSuppressingFireTime, bool bFaceTargetWhenNotFiring, float fAcceptableDistance,
            float fTargetTooFarDistance, Fun_Runtime::Vec3 vGuardPoint, float fGuardDistance);
        void Chase(bool bUseDefendedPosition, Fun_Runtime::cScriptHost *pDefendedObject, Fun_Runtime::OldVec3 vecDefendedPosition,
            float fRadius);
        // RuffKing's no-argument chase; CD2 0x823F4560 builds a cChaseAgent with no defended position.
        void Chase();
        // CD2 script method "IntelliFlee" (0x823F24D8): creates the flee agent and stores the four distances/times it
        // receives before making it active. Parameter names are ours; the CD2 body shows only float moves.
        void IntelliFlee(float fDistance0, float fDistance1, float fValue2, float fTimeout);
        void ResetIntelliFleeTimeout();
        void SetIntelliFleeUpperBodyAnim(bool bUse, int nAnimID);
        void SetIntelliFleeLookBehindAnim(bool bUse, int nLookAnimID, int nTurnAnimID, float fMinTime, float fMaxTime);
        void SetIntelliFleeCowerAnim(int nStartAnimID, int nLoopAnimID, int nEndAnimID);
        void SetIntelliFleePanicAnim(int nAnimID);
        // By value: its invoke (0x823FAF08) builds the Vec3 in the slot its member pointer has left, as for the other
        // by-value vectors; a reference parameter gets a slot of its own.
        void SetWanderFleeAvoidPosition(Fun_Runtime::Vec3 vPosition);
        void SetWanderFleeAvoidObject(cGameBase *pObject);
        void SetWanderFleeUpperBodyAnim(bool bUse, int nAnimID);
        void SetWanderFleeLookBehindAnim(bool bUse, int nLookAnimID, int nTurnAnimID, float fMinTime, float fMaxTime);
        void Follow(float fMinDistance, float fMaxDistance);
        // RuffKing's cReactionAgent::ActivateAgent parameters; CD2's copy (0x823F2A40, four callers) is this object's.
        void Reaction(const Fun_Runtime::Vec3 &vReactionPos, char nReaction, unsigned int nReactionFlags,
            float fReactionChance, Fun_Runtime::Vec3 *pReactionSourceVelo);
        // CD2's script invoke (0x823FB070) passes the object handle in r4, then distance, firing, face, fire
        // pause; the body does not use the handle (the C++ parameter is present only for the script signature).
        void SafeDistancePrimaryFire(Fun_Runtime::cScriptHost *pTarget, float fDistance, bool bFiringEnabled,
            bool bFaceTargetWhenNotFiring, float fFirePauseTime);
        void ProtectPosition(float fRadius, Fun_Runtime::OldVec3 vPosition, float fSuppressingFireTime);
        void ClearBrainState();
        void CloseAttack(float fTime);
        // CD2 script methods 0x823F3CB8..0x823F3EC8: one animation record and its two distance/time arrays.
        // Parameter names are ours; the bodies show only an int ID and two floats.
        void SetCloseAttackStandingAttack1Anim(int nAnimID, float fDistance, float fTime);
        void SetCloseAttackStandingAttack2Anim(int nAnimID, float fDistance, float fTime);
        void SetCloseAttackRunningAnimationIDs(int nAnimID, float fDistance, float fTime);
        void SetCloseAttackStompAnimationIDs(int nAnimID, float fDistance, float fTime);
        void ProtectObject(float fRadius, cGameBase *pObject, float fSuppressingFireTime);
        void Brake(bool bBrakeFlag, float fStopSpeed);
        // RuffKing's cFaceAgent::ActivateAgent with a point; CD2's copy (0x823F43B8, four callers) is this object's.
        void Face(float fTolerance, const Fun_Runtime::OldVec3 &vPointToFace);
        void Circle(float fDistance, bool bAdjustMovement, bool bLockDirection, float fTimeout);
        // CD2 script method "SetMovementType" (0x823F3650): stores m_nMovementType and sets the character's speeds.
        void SetMovementType(unsigned char nMovementType);
        void BackAway(bool bAdjustMovement, float fSafeDistance, float fTooCloseDistance);
        void Dodge(bool bFiringEnabled, bool bFaceTargetWhenNotFiring);
        void MoveAndFace(Fun_Runtime::OldVec3 vecPos, bool bUsePrecision, float fStuckTimeout, float fAcceptableDistance);
        void PrimaryFire(float fTolerance);
        void SecondaryFire(float fTolerance);
        void Throw(float fTolerance);
        void UpperBodyAnimateAndFace();
        void StoreItem();
        void PickUpItem();
        void PickUp();
        void Drop();
        void Crouch();
        void Uncrouch();
        void EnterVehicle(Vehicle::cVehicle *pVehicle, int nSeatID);
        void ExitVehicle();
        // The other script methods CD2's RegisterMethods (0x823ECDF0) registers under these names, with the parameters
        // their invokes read. A script object's class is not visible in an invoke, only that it holds its script host at
        // +0x1C: where the body does not show the class either, the type below is the least its use needs. Parameter
        // names are ours.
        void MoveToAndEnterVehicle(PHYSICS::cBody *pVehicle, int nSeatID);
        void MoveToAndPickUpItem(PHYSICS::cBody *pItem);
        void Flee(bool bUseRadius, Fun_Runtime::OldVec3 vecCentrePosition, float fRadius, float fDistance,
            bool bFiringEnabled, bool bFaceTargetWhenNotFiring);
        void WanderFlee(bool bRequestUpdate, bool bUseTimeout, float fTimeout);
        void Panic(bool bUseRadius, Fun_Runtime::OldVec3 vecCentrePosition, float fRadius);
        void Wander(bool bRequestUpdate);
        // Both registered at 0x82580578, the linker's one empty function: their bodies are gone in CD2.
        void SetAdditionalDriveParrams(float, float, float, float, float, float, float) {}
        void SetDriveStyles(bool, bool, bool, bool, bool, bool, bool) {}
        // CD2 script method "SetScaledMovementSpeed" (0x823F3398): scales the speed with the target's distance (the
        // arguments' names are ours) and picks the movement type that speed needs.
        void SetScaledMovementSpeed(float fNearDistance, float fFarDistance, float fVariation);
        // CD2 0x823F3808, called by the two methods above with the speed they settle on. The name is ours.
        void SetMovementSpeed(float fSpeed);
        void EquipItem(PHYSICS::cBody *pItem, float fTolerance);
        cAiTargetInfo *RetTargetInfo() { return m_TargetCache.RetTargetInfo(); }
        cCharacterEntityIF *RetNearestVisibleEnemy(float, float);
        PHYSICS::cBody *RetNearestCarriableObject(float fDistance);
        cGameBase *RetNearestObjectOfType(float fDistance, const char *sTypeName);
        Fun_Runtime::OldVec3 RetPosFromYaw(float fDistance, float fYaw);
        Fun_Runtime::OldVec3 RetPosFromDirection(float fDistance, Fun_Runtime::OldVec3 vecDirection);
        Fun_Runtime::OldVec3 RetPosAwayFromObject(cGameBase *pObject);
        cCharacterEntityIF *RetKiller() { return m_pKiller; }
        void SetRooftopPoint(void *pRooftopPoint);
        void TeleportToNamedLocation(const char *sName);
        void InflictHandToHandDamage(cGameBase *pTarget, Fun_Runtime::Vec3 vecPosition, Fun_Runtime::Vec3 vecDirection,
            float fDamage, int, int, int);
        Vehicle::cVehicle *RetVehicleForJacking(float, float);
        void Face(float fTolerance);
        void ChaseAndReload();
        void Intercept();
        // RuffKing's cAmbientTrafficDrivingAgent::ActivateAgent(entity, nInitialEdge, false) and
        // cFleeingDangerAgent::ActivateAgent(entity, vDangerPosition), as cChaseBehaviour's EnterDrivingTraffic and
        // EnterDriveFleeing call them; CD2's copies (0x823F1610, 0x823F16E8) are this object's. The names are ours.
        void ActivateAmbientTrafficDrivingAgent(unsigned int nInitialEdge, bool bFlag);
        void ActivateFleeingDangerAgent(const Fun_Runtime::Vec3 &vDangerPosition);
        // RuffKing's cCharacterInterface::PlayGenericFullBodyAnimation(nAnimID, nFlags); CD2's (0x823F2DB0, seven
        // callers) reads the full-body animation parameters at 0x4B0.., so it is this class's.
        void PlayGenericFullBodyAnimation(int nAnimID, unsigned int nFlags);
        // RuffKing's cFullBodyAnimateAgent::ActivateAgent(entity, nAnimID, nFlags, ...), as FreakBase::STATE_Enter_Detonate
        // calls it with 0x1B59F and 0x14; CD2's copy (0x823F2F90, four callers) is this object's. The name is ours.
        void ActivateFullBodyAnimateAgent(int nAnimID, unsigned int nFlags);
        // CD2 0x823F2E98: the same full-body activation with an explicit blend time and rate (the Reaper states'
        // attack data supplies them). The name is ours.
        void ActivateFullBodyAnimateAgent(int nAnimID, unsigned int nFlags, float fBlendTime, float fRate);
        // RuffKing's cAmbientAnimAgent::ActivateAgent(entity, aParams, ...), as FreakBase::OnAmbient calls it; CD2's copy
        // (0x823F3290, five callers) is this object's and takes the parameters only. The name is ours.
        void ActivateAmbientAnimAgent(const Fun_Runtime::cVectorip<cAnimParams *, 10> &aParams);

        // CD2's cAiPlayer adds slot 125 (0x823E92B8) after this interface's 115..124 slots.
        virtual void vf115(); virtual void vf116(); virtual void vf117(); virtual void vf118(); virtual void vf119();
        // 120, 122 and 123 are named by the script methods "IsTrafficClear", "RetRadius" and "IsVehicleOperable",
        // whose registered addresses are this class's vcall thunks for those slots (0x823FCBC8, 0x823FCBF0, 0x823FCBB8).
        virtual bool IsTrafficClear(); virtual void vf121(); virtual float RetRadius();
        virtual bool IsVehicleOperable(Vehicle::cVehicle *pVehicle);
        // CD2 slot 124's cPlayer override (0x82723C80) copies the script host's position into an out parameter.
        // The parameter types are ours, from that body.
        virtual bool vf124(Fun_Runtime::cScriptHost *pObj, Fun_Runtime::Vec3 *pOut);

        // CD2: cCharacterEntityIF's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void SetGameImportance(int nGI); // 51: 0x823F0300
        virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity); // 61: 0x823F4828
        virtual void vf75(); // 75: 0x8224C0C0
        virtual void vf76(); // 76: 0x82360140
        virtual void vf80(); // 80: 0x823EF740
        virtual void vf81(); // 81: 0x823EF860
        virtual void vf84(); // 84: 0x823EF930
        virtual void vf87(); // 87: 0x823F0230
        virtual void vf90(); // 90: 0x823F0180
        virtual bool ForceIntoVehicle(Vehicle::cVehicle *,unsigned int); // 100: 0x823F46C0
        virtual bool ForceOutOfVehicle(); // 101: 0x823F46D0
        virtual void vf105(); // 105: 0x823F0260
        virtual void vf106(); // 106: 0x823F02B0
        virtual bool IsA(Fun_Runtime::cClass const &) const; // cRegisteredClass 1: 0x8222FC18
    public:
        CD2_LAYOUT_CHECKS(cCharacterEntityIF,
            CD2_SIZE(cCharacterEntityIF, 0x540)
            CD2_OFFSET(cCharacterEntityIF, m_upperbodyAnimationParams, 0x480)
            CD2_OFFSET(cCharacterEntityIF, m_fullbodyAnimationParams, 0x4B0)
            CD2_OFFSET(cCharacterEntityIF, m_TargetCache, 0x4E0)
            CD2_OFFSET(cCharacterEntityIF, m_pKiller, 0x4E8)
            CD2_OFFSET(cCharacterEntityIF, m_n4F8, 0x4F8)
            CD2_OFFSET(cCharacterEntityIF, m_pAIEntity, 0x504)
            CD2_OFFSET(cCharacterEntityIF, m_pCharacterBrain, 0x508)
            CD2_OFFSET(cCharacterEntityIF, m_nPerceptionOptions, 0x533)
            CD2_OFFSET(cCharacterEntityIF, m_bBreakTrafficLaws, 0x53A)
            CD2_OFFSET(cCharacterEntityIF, m_nMovementType, 0x50C)
            CD2_OFFSET(cCharacterEntityIF, m_nMaxAiToAiVisibilityLevel, 0x51C)
            CD2_OFFSET(cCharacterEntityIF, m_bCheckingTargetTooClose, 0x534)
            CD2_OFFSET(cCharacterEntityIF, m_bCheckingTargetAreaClear, 0x535)
            CD2_OFFSET(cCharacterEntityIF, m_bCheckingTargetPathClear, 0x536)
            CD2_OFFSET(cCharacterEntityIF, m_bCheckingTargetBlocked, 0x537)
            CD2_OFFSET(cCharacterEntityIF, m_bBulletSoundLODDeafnessEnabled, 0x539)
            CD2_OFFSET(cCharacterEntityIF, m_pRooftopPoint, 0x524))
    };
}

#endif // AI_CCHARACTERENTITYIF_H
