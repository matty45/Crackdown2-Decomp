// CD2 constructor 0x821F09C8 confirms this behaviour-base chain; remaining instance fields are incomplete.
#include "AI/cNPCArmourySetup.h"
#include "AI/NPCArmedBehaviour.h"
#include "AI/cCoverPoint.h"
#include "VFX/cParticleEffectInstance.h"
#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
#ifndef AI_CellGuard_H
#define AI_CellGuard_H

#include "rws/attributes.h"

namespace AI
{
    class cAIEventSubscription;

    class CellGuard : public AI::NPCArmedBehaviour, public cNPCArmourySetup
    {
    public:
        // RuffKing's enums; CD2's OnReplicatedEnter (0x824C0EB8) tests eDEAD as 0x20 and enters eSetupState (1).
        enum eFSM
        {
            eEnter = 0,
            eUpdate,
            eExit,
        };
        enum eStates
        {
            eNULL = 0,
            eSetupState,
            eIdle,
            eMovingToIdle,
            ePatrol,
            eReadyIdle,
            eIdleWander,
            eAmbientEvent,
            ePKEncourageAgent,
            eFiringFlare,
            eInvestigate,
            eInvestigate_Lookat,
            eInvestigate_StandDown_Timer,
            eInvestigate_StandDown_Animate,
            eInvestigate_Wander,
            eAdvanceToAttackRange,
            eAttackAdvance,
            eValidatePosition,
            eAttackStatic,
            eAttackRetreat,
            eMoveToCover,
            eCoveredEngage,
            eRespawning,
            eRespawn_Wander,
            eMovingToVehicle,
            eVehicleDriver,
            eVehiclePassenger,
            eVehicleStopping,
            eVehicleExitting,
            eRappelling,
            ePostRappelling,
            eReacting,
            eDEAD,
        };
        // CD2 table 0x8210A8E0 extends the inherited interface at these slots.
        virtual float vf132();
        virtual void vf133();
        virtual void vf134();
        virtual void vf135();
        virtual void vf136();
        virtual void vf137();
        virtual void vf138();
        // RuffKing's last own virtual; CD2's OnReplicatedEnter calls slot 139 with 0.0f after entering eSetupState.
        virtual void UpdateState(float fDeltaTime);

        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 descriptor pointer 0x8381f1c0; its initializer names CellGuard.
        static const Fun_Runtime::cClass *ms_pCellGuardClass;
        // CD2 factory 0x824C0B70 forwards only this, without a prototype argument.
        CellGuard();
        // CD2 table 0x8210A8E0 overrides the armed base's seven pure state callbacks
        // with the shared empty body at 0x82580578; names come from RuffKing.
        virtual void OnIdle();
        virtual void OnInvestigating();
        virtual void OnPatrolling();
        virtual void OnAttacking();
        virtual void OnCover();
        virtual void OnAmbient();
        virtual void OnDrive();
        // CD2 descriptor 0x82250988 names this class; spawning registration 0x82F95B88.
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);

        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;

    public:
        // CD2 table 0x8210A8E0: overrides relative to NPCArmedBehaviour.
        virtual void OnEnter(); // slot 68: 0x824C1880
        virtual void OnExit(); // slot 69: 0x824C1BF0
        virtual void Update(float fDeltaTime); // slot 71: 0x82250650
        virtual void OnAttacked(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &, cAIEvent *); // slot 73: 0x824C1F48
        virtual void OnDetectedEnemy(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &, cAIEvent *); // slot 74: 0x824C1CC8
        virtual void OnHeardSuspiciousSound(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &, cAIEvent *); // slot 75: 0x824C2078
        virtual void OnObjectApproached(CHARACTER::cCharacter *, PHYSICS::cDynamicBody *, const Fun_Runtime::Vec3 &, cAIEvent *); // slot 77: 0x824C11C8
        virtual void OnCharacterEvent(unsigned char nEventType, unsigned char nEventSubType, unsigned char nEvent); // slot 80: 0x824C2700
        virtual void OnAnimationEvent(unsigned char, int, short); // slot 81: 0x824C3070
        virtual void OnAttachSatchelCharge(Equip::cCWSatchelCharge *); // slot 82: 0x824C1FF8
        virtual void OnAmbient(const Fun_Runtime::cVectorip<cAnimParams *, 10> &, float); // slot 83: 0x824C2A50
        virtual void SetReactResupplyPoint(const Fun_Runtime::Vec3 &, const Fun_Runtime::Vec3 &); // slot 85: 0x824C14C0
        virtual void SetAmbientTarget(Activity::cSquadMemberSpawnPoint *pTarget); // slot 87: 0x824C2D90
        virtual unsigned char GetStateReplicationInfo() const; // slot 89: 0x824C0EA0
        virtual void OnReplicatedEnter(unsigned char); // slot 97: 0x824C0EB8

    private:
        // RuffKing's names; CD2 0x824C1670 / 0x824C1758.
        void SubscribeNotifications();
        void UnsubscribeNotifications();
        unsigned char CanEngage() const;
        bool CanReact() const;
        void RestoreState();
        // RuffKing's CellGuard::SetTargetAndEnemy; its out-of-line body lies in CD2's order-list region (0x82281F58).
        void SetTargetAndEnemy(CHARACTER::cCharacter *pCharacter, const Fun_Runtime::Vec3 &vPos, bool bInformSquad);

        // RuffKing's names, types and order (its +0x14C..+0x154); GetStateReplicationInfo (0x824C0EA0) returns the
        // next state, or the current one when there is none.
        // CD2 subscription results (SubscribeNotifications 0x824C1670 stores them, UnsubscribeNotifications
        // 0x824C1758 clears them). Names after the event id subscribed; ours, no reference name.
        cAIEventSubscription *m_pSubscribe6;    // 0xF0
        cAIEventSubscription *m_pSubscribe3B;   // 0xF4
        cAIEventSubscription *m_pSubscribe3A;   // 0xF8
        cAIEventSubscription *m_pSubscribe37;   // 0xFC
        cAIEventSubscription *m_pSubscribe2C;   // 0x100
        // RuffKing's field order: cPatrolRoute::sNode const* (0x104), cCoverPoint* (0x108), cParticleEffectInstance*
        // (0x10C). The node type is not modelled; OnExit only clears the pointer.
        const void *m_pLastNode;                // 0x104
        cCoverPoint *m_pCoverPoint;             // 0x108
        VFX::cParticleEffectInstance *m_pEffectInstance; // 0x10C
        eStates m_StoredState;                  // 0x110
        eStates m_CurrentState;                 // 0x114
        eStates m_NextState;                    // 0x118
        eFSM m_StatePosition;                   // 0x11C
        unsigned char m_unmodelled120[0x1A0 - 0x120];

        CD2_LAYOUT_CHECKS(CellGuard,
            CD2_SIZE(CellGuard, 0x1A0)
            CD2_OFFSET(CellGuard, m_pLastNode, 0x104)
            CD2_OFFSET(CellGuard, m_pCoverPoint, 0x108)
            CD2_OFFSET(CellGuard, m_pEffectInstance, 0x10C)
            CD2_OFFSET(CellGuard, m_StoredState, 0x110)
            CD2_OFFSET(CellGuard, m_CurrentState, 0x114)
            CD2_OFFSET(CellGuard, m_NextState, 0x118)
            CD2_OFFSET(CellGuard, m_StatePosition, 0x11C))
    };
}

#endif
