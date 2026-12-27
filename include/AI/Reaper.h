#include "gom/object_prototype.h"
#ifndef AI_REAPER_H
#define AI_REAPER_H

#include "gom/non_game_base.h"
#include "AI/FreakBase.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "rws/attributes.h"
#include "CHARACTER/cActionDataReaperJump.h"

namespace AI
{
    class Reaper : public FreakBase
    {
    public:
        // Burn's Reaper states, after FreakBase's. CD2's state helpers enter these values directly.
        enum eReaperState
        {
            eState_FirstReaperState = 16,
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

        // RuffKing/Burn's attack kinds; UpdateNextAttackTime takes one of them.
        enum eReaperAttack
        {
            eReaperAttack_PropThrow = 0,
            eReaperAttack_AcidLob,
            eReaperAttack_Barge,
            eReaperAttack_JumpBomb,
            eReaperAttack_JumpSlash,
            eReaperAttack_JumpAcid,
            eReaperAttack_AcidFire,
            eReaperAttack_Rush,
            eReaperAttack_H2H,
            eReaperAttack_Beacon,
            eReaperAttack_Total,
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
            // RuffKing/Burn's attack data and counts; CD2's state helpers copy these entries.
            tFreakAttackAnimData m_GroundAttackData[4];     // 0x1D0
            tFreakAttackAnimData m_BeaconAttackData[4];     // 0x220
            tFreakAttackAnimData m_StandingAttackData[6];   // 0x270
            tFreakAttackAnimData m_AlertedData[4];          // 0x2E8
            tFreakAttackAnimData m_RushAttackData[1];       // 0x338
            tFreakAttackAnimData m_LookUpData[1];           // 0x34C
            const unsigned char m_nGroundAttackCount;       // 0x360
            const unsigned char m_nBeaconAttackCount;       // 0x361
            const unsigned char m_nStandingAttackCount;     // 0x362
            const unsigned char m_nAlertedCount;            // 0x363
            unsigned char m_unmodelled364[0x370 - 0x364];

            // RuffKing's inline; CD2 inlines it into STATE_Enter_Alerted (0x824B3150).
            const tFreakAttackAnimData &RetRandomAlertedAnim() const
            {
                return RetRandomAttack(m_AlertedData, m_nAlertedCount);
            }

            CD2_LAYOUT_CHECKS(ReaperPrototype,
                CD2_SIZE(ReaperPrototype, 0x370)
                CD2_OFFSET(ReaperPrototype, m_fAcidLobThrowFactor, 0xB0)
                CD2_OFFSET(ReaperPrototype, m_fAtkMinDelay, 0xD0)
                CD2_OFFSET(ReaperPrototype, m_bAtkEnabled, 0x1A4)
                CD2_OFFSET(ReaperPrototype, m_bCanJump, 0x1B8)
                CD2_OFFSET(ReaperPrototype, m_fAcidSpreadInSpeed, 0x1CC)
                CD2_OFFSET(ReaperPrototype, m_AlertedData, 0x2E8)
                CD2_OFFSET(ReaperPrototype, m_RushAttackData, 0x338)
                CD2_OFFSET(ReaperPrototype, m_LookUpData, 0x34C)
                CD2_OFFSET(ReaperPrototype, m_nAlertedCount, 0x363))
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
        virtual void Notify(cAIEvent *pEvent); // cScriptHost slot 2: 0x824B73C8

    protected:
        typedef tBehaviourState<Reaper> ReaperState;
        // RuffKing/Burn's Reaper states and helpers; CD2's code lines up with their signatures and behavior.
        // GetState (CD2 0x824B4D38) puts all of these in its table. The first two are empty (0x82580578).
        void STATE_Enter_Tracking();
        void STATE_Enter_MovingNearTarget();
        void STATE_Enter_LobbingAcid();                 // 0x824B4080
        void STATE_Enter_Barge();                       // 0x824B44B0
        void STATE_Enter_PropPickup();                  // 0x824B46D8
        void STATE_Update_JumpInAir(float fDeltaTime);  // 0x824B41E0
        void STATE_Update_PropPickup(float fDeltaTime); // 0x824B4810
        void STATE_AnimEvent_JumpInAir(unsigned char nType, int nBaseState, short nEventID); // 0x824B42F0
        void STATE_Enter_FiringAcid();
        void STATE_Update_FiringAcid(float);
        void STATE_AnimEvent_FiringAcid(unsigned char nType, int nBaseState, short nEventID);
        void STATE_Update_JumpLaunch(float fDeltaTime);
        void STATE_Exit_PropPickup();
        // Burn's; CD2 0x824B4B90 throws the carried prop or resumes chasing/idle.
        void STATE_Enter_PropThrow();
        // Burn's; CD2 0x824B3620 follows the target and chooses chasing or firing acid.
        void STATE_Update_Tracking(float fDeltaTime);
        bool TryExecuteAttack();
        // Burn's; CD2 0x824B5E68 schedules the attack's minimum delay in game-time milliseconds.
        void UpdateNextAttackTime(eReaperAttack attack);
        // RuffKing/Burn's; CD2 0x824B5F40 staggers all ten attack times within their minimum delays.
        void RandomiseNextAttackTimes();
        void FireAcidAtTarget();
        // Burn's; CD2 0x824B6718 launches the reaper at a point with the selected jump kind. The call sites pass the
        // returned Vec3 straight through (CD2's callers keep the hidden-return address in the argument register), so
        // the point is taken by value.
        void JumpToPoint(Fun_Runtime::Vec3 point, CHARACTER::eReaperJumpType type, bool bDropPointToGround,
                         bool bSnapToLandingPoint);
        bool HasLoSToTarget();
        // Burn's; CD2 0x824B7488 re-targets the previous target before entering PropThrow.
        void OnPickedUpObject();
        // Burn's; CD2 0x824B6B18 handles the jump character events.
        void OnJumpCEvent(unsigned char eEvent);
        // Burn's; CD2 0x824B7F78 returns the pickup target's position raised half a unit.
        Fun_Runtime::Vec3 RetPickupTargetPosition() const;
        // Burn's attack helpers: each enters its state after facing the target.
        bool TryHand2Hand(CHARACTER::cCharacter &target);
        bool TryAcidFire(CHARACTER::cCharacter &target);
        // Burn's; CD2 0x824B6048 / 0x824B6118 start a slash or bomb jump at the target's script position.
        bool TryJumpSlash(CHARACTER::cCharacter &target);
        bool TryJumpBomb(CHARACTER::cCharacter &target);
        // Burn's; CD2 0x824B6390 enters Barge only while closing on the target and the local player is not busy.
        bool TryBarge(CHARACTER::cCharacter &target);
        // Burn's; CD2 0x824B6490 enters RushAttack when the target is moving fast enough and faces this freak.
        bool TryRushAttack(CHARACTER::cCharacter &target);
        // Burn's; CD2 0x824B6400 lobs acid only at a grounded target.
        bool TryAcidLob(CHARACTER::cCharacter &target);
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

