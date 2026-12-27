// CD2 constructor 0x824D8370 confirms this behaviour-base chain; remaining instance fields are incomplete.
#include "gom/non_game_base.h"
#include "gom/object_prototype.h"
#ifndef AI_Squad_H
#define AI_Squad_H

#include "rws/attributes.h"
#include "fun_runtime/class.h"
#include "fun_runtime/vectorip.h"
#include "fun_runtime/vec3.h"
#include "network/cReplicatedClass.h"

#include "Activity/cSquadSpawnPoint.h"

namespace Activity { class cSquadMemberSpawnPointBase; }

namespace AI
{
    class Squad : public cNonGameBase, public cReplicatedClass
    {
    public:
        // CD2 constructor 0x824D8370 places cReplicatedClass at +0x80 (16-byte aligned after cNonGameBase).
        virtual bool IsOwnedLocally() override;
        virtual void SetPingedFieldStatesForNode(unsigned char nNodeID) override;
        virtual bool IsSequential() const override;
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const override;
        virtual unsigned int GetMaxReplicatedFields() const override;
        // CD2 factory 0x824D8220 forwards only this, without a prototype argument.
        Squad();
        // CD2 spawning initializer 0x82F9D350 names placement factory 0x824d8220.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static const Fun_Runtime::cClass *ms_pSquadClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x824D86A8; the descriptive name is ours (RuffKing's equivalent is not identified).
        void MakeSimulatedProxy();
        // RuffKing's name; CD2 0x824D96B8 stores the status and updates each member's AI map status.
        void UpdateSquadStatus(unsigned int nMapStatus);
        // RuffKing's name; CD2's IsATransitioningSquad reads the flag directly, so it is inline here.
        bool IsTransitioning() const { return m_bIsTransitioning; }
        // RuffKing's names; cNonGameBase::SetSquad (0x82653DE8) calls them: CD2 0x824D8B78 and 0x824D8D70.
        void AddMember(cNonGameBase *pMember);
        void NotifyDeleting(cNonGameBase *pMember);
        // Name ours: cNonGameBase::SetSquad reads the flag directly.
        bool IsDeletingMembers() const { return m_bIsDeletingMembers; }
        // RuffKing's name; CD2 0x824DA6A8 counts the free AI spawn slots from the squad's masks.
        unsigned char RetFreeAISlotCount();
        // RuffKing's names; CD2 0x824D9A38 prepares the squad for deletion and asks the activity manager to delete it.
        // PrepareSquadForDelete (CD2 0x824D9AB0) is still work in progress.
        void PrepareSquadForDelete();
        void ForceDelete();
        // RuffKing's names; CD2 0x82347C38 and 0x824DAD60, outside the files written so far.
        void ClearSpawnList();
        void ReGenerateSpawnList();
        // RuffKing's; CD2 expands both into FreakBase::IsSquadTargetCompulsory (0x824AF4C8), and the first into
        // FreakBase::SetTargetFromSquad (0x824AF538).
        cNonGameBase *GetSquadTarget() const { return RetSquadSpawner().GetTargetProp(); }
        bool IsSquadTargetCompulsory() const { return RetSquadSpawner().IsPropTargetCompulsory(); }
    protected:
        // RuffKing's (out of line there, asserting that the spawner is a cSquadSpawnPoint); CD2 expands it.
        Activity::cSquadSpawnPoint &RetSquadSpawner() const
        {
            return *static_cast<Activity::cSquadSpawnPoint *>(m_pSpawner);
        }
        // Member order and names from RuffKing's Squad.h; CD2's constructor 0x824D8370 places every field from
        // m_vRespawnList on 0x30 below RuffKing's offsets, and its zero stores confirm them.
        Fun_Runtime::cVectorip<cNonGameBase *, 32> m_vMembers;  // 0x2B0 (15-byte ctor store: last_ = data_)
        // RuffKing's cList<Activity::cSquadMemberSpawnPointBase *>; its layout is not modelled, size 0x10 in CD2.
        unsigned char m_respawnList[0x10];                      // 0x340
        Fun_Runtime::Vec3 m_vPointOfInterest;                   // 0x350
        unsigned int m_nDeathFlags;                             // 0x360
        unsigned int m_nSpawnFlags;                             // 0x364
        unsigned int m_nDeathMask;                              // 0x368
        unsigned int m_nSpawnMask;                              // 0x36C
        unsigned int m_nAISpawnMask;                            // 0x370
        unsigned int m_nAIRespawnMask;                          // 0x374
        float m_fSpawnTimer;                                    // 0x378
        float m_fTransitionFixupTimer;                          // 0x37C
        unsigned short m_nReceivingNodes;                       // 0x380
        bool m_bIsTransitioning;                                // 0x382
        bool m_bIsReTriggeringNonNW;                            // 0x383
        bool m_bIsDeletingMembers;                              // 0x384
        bool m_bIsDeletingSquad;                                // 0x385
        bool m_bTriggerNonNetSpawns;                            // 0x386
        unsigned char m_nCurrentPrototype;                      // 0x387
        unsigned char m_nDeathCount;                            // 0x388
        unsigned char m_nSpawnCount;                            // 0x389
        unsigned char m_nDisruptedFlags;                        // 0x38A
        bool m_bHasInfiniteRespawners;                          // 0x38B
        unsigned char m_nNumReplicatedFlagBits;                 // 0x38C
        unsigned char m_nReplicatedFlagBitsShift;               // 0x38D
        unsigned char m_nSpawnMapStatus;                        // 0x38E

        CD2_LAYOUT_CHECKS(Squad,
            CD2_SIZE(Squad, 0x390)
            CD2_OFFSET(Squad, m_vMembers, 0x2B0)
            CD2_OFFSET(Squad, m_vPointOfInterest, 0x350)
            CD2_OFFSET(Squad, m_nDeathFlags, 0x360)
            CD2_OFFSET(Squad, m_fSpawnTimer, 0x378)
            CD2_OFFSET(Squad, m_nReceivingNodes, 0x380)
            CD2_OFFSET(Squad, m_bIsReTriggeringNonNW, 0x383)
            CD2_OFFSET(Squad, m_nSpawnMapStatus, 0x38E))
    };
}

namespace Activity
{
    inline AI::Squad *cSquadSpawnPoint::RetSpawnedSquad() const
    {
        return static_cast<AI::Squad *>(m_pSpawned);
    }
}

#endif
