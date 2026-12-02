#include "gom/object_prototype.h"
#ifndef AI_REAPER_H
#define AI_REAPER_H

#include "gom/non_game_base.h"
#include "AI/FreakBase.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "rws/attributes.h"

namespace AI
{
    class Reaper : public FreakBase
    {
    public:
        // Burn's Reaper states, after FreakBase's. CD2's state helpers enter these values directly.
        enum eReaperState
        {
            eState_Tracking = 16,
            eState_MovingNearTarget = 17,
            eState_FiringAcid = 18,
            eState_LobbingAcid = 19,
            eState_JumpLaunch = 20,
            eState_JumpInAir = 21,
            eState_JumpLand = 22,
            eState_Barge = 23,
            eState_PropPickup = 24,
            eState_PropThrow = 25,
            eState_PropAttack = 26,
            eState_ReaperTotal = 27
        };

        // CD2 table 0x82109970 has 179 primary slots, as FreakBase's: Reaper's CEventHandler table (its first word the
        // adjustor thunk 0x824BAA00) starts at 0x82109C3C, 179 words on. Reaper adds no primary virtual.

        // CD2 spawning initializer 0x82F93F90 names placement factory 0x824b26a8.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        // CD2 0x824B27E0, out of line: SpawnFromPrototype tail-calls it with the prototype.
        Reaper(GOM::cObjectPrototype *prototype);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pReaperClass;

        Reaper();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        // RuffKing: Reaper::ReaperPrototype : FreakPrototype, 880 bytes. CD2's MakeNew (0x824B2640) allocates 0x370 and
        // calls this constructor (0x824B80A8), which calls FreakPrototype's (0x824B0B78).
        class ReaperPrototype : public FreakPrototype
        {
        public:
            ReaperPrototype(const RWS::CAttributePacket &);

        public:
            // RuffKing/Burn layout; CD2's prototype constructor (0x824B80A8) gives the same 0x370 size. The
            // bone members are Anim::etCommonSkeletonBone (4 bytes), declared as int here.
            float m_fAcidLobThrowFactor;            // 0xB0
            int m_nBurstVFX;                        // 0xB4
            unsigned char m_nSlashAtkKnockdownPct;  // 0xB8
            float m_fBurstVFXScale;                 // 0xBC
            float m_fBombJumpLaunchSpeed;           // 0xC0
            float m_fSlashJumpLaunchSpeed;          // 0xC4
            float m_fMinPropMassForThrow;           // 0xC8
            float m_fOurGravity;                    // 0xCC
            float m_fAtkMinDelay[10];               // 0xD0
            float m_fAtkMinRangeSq[10];             // 0xF8
            float m_fAtkMaxRangeSq[10];             // 0x120
            float m_fAtkMaxHeightDelta[10];         // 0x148
            float m_fAtkMaxTargetSpeed[10];         // 0x170
            int m_nStandingAcidLaunchBone;          // 0x198
            int m_nFlyingAcidLaunchBone;            // 0x19C
            float m_fGroundSmashRange;              // 0x1A0
            bool m_bAtkEnabled[10];                 // 0x1A4
            bool m_bAtkLoS[10];                     // 0x1AE
            bool m_bCanJump;                        // 0x1B8
            bool m_bBargeAttackEndsWithGroundSmash; // 0x1B9
            float m_fAttackContactDP;               // 0x1BC
            float m_fLookUpDistanceSq;              // 0x1C0
            unsigned int m_nAcidShotsInBurst;       // 0x1C4
            float m_fAcidSpreadAtTarget;            // 0x1C8
            float m_fAcidSpreadInSpeed;             // 0x1CC
            // RuffKing/Burn's tFreakAttackAnimData arrays and attack counts (0x1D0..0x363) are not modelled yet.
            unsigned char m_unmodelled1D0[0x370 - 0x1D0];

            CD2_LAYOUT_CHECKS(ReaperPrototype,
                CD2_SIZE(ReaperPrototype, 0x370)
                CD2_OFFSET(ReaperPrototype, m_fAcidLobThrowFactor, 0xB0)
                CD2_OFFSET(ReaperPrototype, m_fAtkMinDelay, 0xD0)
                CD2_OFFSET(ReaperPrototype, m_bAtkEnabled, 0x1A4)
                CD2_OFFSET(ReaperPrototype, m_bCanJump, 0x1B8)
                CD2_OFFSET(ReaperPrototype, m_fAcidSpreadInSpeed, 0x1CC))
        };

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // CD2: Reaper's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void OnEnter(); // 68: 0x824B2A38
        virtual void OnExit(); // 69: 0x824B2C30
        virtual void Update(float fDeltaTime); // 71: 0x824B5330
        virtual void OnEnterReplicatedState(unsigned char); // 72: 0x824B2CD8
        virtual void OnCharacterEvent(unsigned char,unsigned char,unsigned char); // 80: 0x824B69F0
        virtual unsigned char GetStateReplicationInfo() const; // 89: 0x824B2D68
        virtual void PreUpdateAllStates(float); // 96: 0x824B2DB0
        virtual void ChangeState(unsigned char); // 99: 0x824B5518
        virtual IBehaviourState *GetState(unsigned char); // 100: 0x824B4D38
        virtual void InitBehaviour(); // 101: 0x824B2B08
        virtual void STATE_Enter_Alerted(); // 104: 0x824B3150
        virtual void STATE_Enter_Chasing(); // 108: 0x824B31F0
        virtual void STATE_Enter_Attacking(); // 109: 0x824B3760
        virtual void STATE_Enter_RushAttack(); // 110: 0x824B3ED0
        virtual void STATE_Update_PostSpawn(float); // 115: 0x824B2E18
        virtual void STATE_Update_FacingUp(float); // 117: 0x824B4CC0

    public:
        // CD2 table 0x82109970 differs from FreakBase at these inherited slots.
        virtual void SetReactResupplyPoint(const Fun_Runtime::Vec3 &, const Fun_Runtime::Vec3 &); // slot 85: 0x824A8A90
        virtual void STATE_Update_Chasing(float); // 120: 0x824B3278
        virtual void STATE_Update_RushAttack(float); // 121: 0x824ADFA0
        virtual void STATE_Update_Circling(float); // 125: 0x824B3058
        virtual void STATE_AnimEvent_Attacking(unsigned char, int, short); // 141: 0x824B3940
        virtual void STATE_AnimEvent_RushAttack(unsigned char, int, short); // 142: 0x824B3D28
        virtual void STATE_Attacked_Idle(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &, cAIEvent *); // 147: 0x824B30A8
        virtual void STATE_Attacked_Ambient(CHARACTER::cCharacter *, const Fun_Runtime::Vec3 &, cAIEvent *); // 148: 0x824B4C78
        virtual void STATE_ReachedDestination_Chasing(bool); // 152: 0x824B35C0
        virtual const char *RetStringForState(unsigned char); // 157: 0x824B8050
        virtual bool OnStuck(); // 161: 0x824B6D80
        virtual void OnRouteEvent(const cBasePatrolRouteEvent &); // 162: 0x824B7020
        virtual void OnFullBodyAnimFinished(); // 165: 0x824B7290
        virtual void OnTargetLost(); // 166: 0x824B6548
        virtual void SetHostileTarget(CHARACTER::cCharacter *); // 171: 0x824B65E8
        virtual float RetMaxTargetHeightDelta() const; // 173: 0x824B7F50

    public:
        // CD2 table 0x82109970 differs from FreakBase at these inherited slots.
        virtual void EnterStateCold(unsigned char); // 102: 0x824BACF0
        virtual void STATE_Enter_Idle(); // 106: 0x824BB7B8
        // CD2's cSafeDeletable table 0x82001740 differs from FreakBase's (0x82109FBC) at this slot.
        virtual void Slot2(); // cSafeDeletable 2: 0x824B73C8

    protected:
        // RuffKing/Burn's Reaper states and helpers; CD2's code lines up with their signatures and behavior.
        void STATE_Enter_FiringAcid();
        void STATE_Update_FiringAcid(float);
        void STATE_AnimEvent_FiringAcid(unsigned char nType, int nBaseState, short nEventID);
        void STATE_Exit_PropPickup();
        bool TryExecuteAttack();
        void FireAcidAtTarget();
        bool HasLoSToTarget();
        // Burn's attack helpers: each enters its state after facing the target.
        bool TryHand2Hand(CHARACTER::cCharacter &target);
        bool TryAcidFire(CHARACTER::cCharacter &target);
        // CD2's constructor (0x824B27E0) initializes these at the offsets shown; the member names and order are
        // RuffKing/Burn's, whose Reaper layout agrees with CD2's code.
        unsigned int m_nNextAtkTimes[10];               // 0x120 (memset 0x28)
        Fun_Runtime::Vec3 m_vcJumpTarget;               // 0x150
        Fun_Runtime::Vec3 m_vcLastAttackBonePos;        // 0x160
        Fun_Runtime::Vec3 m_vcAcrossTarget;             // 0x170
        Fun_Runtime::Mtx m_mtxForceTransformOnLanding;  // 0x180 (identity)
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pPrevTarget;                // 0x1C0
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cDynamicBody> m_pPickupTarget;  // 0x1D0
        // The three event subscriptions InitBehaviour (0x824B2B08) creates (events 0x8F, 0x29, 0x32); CD2 adds two
        // where RuffKing/Burn have one (m_pTriggerJumpSub). The array name is ours.
        cAIEventSubscription *m_aJumpEventSubs[3];      // 0x1E0
        ReaperPrototype *m_pReaperPrototype;            // 0x1EC
        unsigned int m_nStateTimeout;                   // 0x1F0
        int m_nAttackBone;                              // 0x1F4 (13 = eBone_Invalid?)
        float m_fDistToTarget2DSq;                      // 0x1F8
        float m_fLastDistToTarget2DSq;                  // 0x1FC
        float m_fHeightDeltaTarget;                     // 0x200
        float m_fTargetAvgSpeed;                        // 0x204
        float m_fARLaunchDist;                          // 0x208
        bool m_bPowerAttackDidDamage;                   // 0x20C
        bool m_bNoPathToTarget;                         // 0x20D
        bool m_bFacingLandingPoint;                     // 0x20E
        bool m_bARSpawned;                              // 0x20F
        bool m_bARWindowBurst;                          // 0x210
        bool m_bDoingPropAttackJump;                    // 0x211
        bool m_bDoingSpawnJump;                         // 0x212
        bool m_bPlayAlertOnJumpLanding;                 // 0x213
        bool m_bSniper;                                 // 0x214
        bool m_bPlayAlertedLookUp;                      // 0x215

        CD2_LAYOUT_CHECKS(Reaper,
            CD2_SIZE(Reaper, 0x220)
            CD2_OFFSET(Reaper, m_nNextAtkTimes, 0x120)
            CD2_OFFSET(Reaper, m_vcJumpTarget, 0x150)
            CD2_OFFSET(Reaper, m_vcLastAttackBonePos, 0x160)
            CD2_OFFSET(Reaper, m_vcAcrossTarget, 0x170)
            CD2_OFFSET(Reaper, m_mtxForceTransformOnLanding, 0x180)
            CD2_OFFSET(Reaper, m_pPrevTarget, 0x1C0)
            CD2_OFFSET(Reaper, m_pPickupTarget, 0x1D0)
            CD2_OFFSET(Reaper, m_aJumpEventSubs, 0x1E0)
            CD2_OFFSET(Reaper, m_pReaperPrototype, 0x1EC)
            CD2_OFFSET(Reaper, m_nStateTimeout, 0x1F0)
            CD2_OFFSET(Reaper, m_nAttackBone, 0x1F4)
            CD2_OFFSET(Reaper, m_fDistToTarget2DSq, 0x1F8)
            CD2_OFFSET(Reaper, m_fARLaunchDist, 0x208)
            CD2_OFFSET(Reaper, m_bSniper, 0x214)
            CD2_OFFSET(Reaper, m_bPlayAlertedLookUp, 0x215))
    };
}

#endif

