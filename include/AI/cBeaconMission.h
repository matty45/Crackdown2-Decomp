#include "AI/cMission.h"
// Mission base restored from the registered parent and reference hierarchy; instance fields remain incomplete.
#ifndef AI_CBEACONMISSION_H
#define AI_CBEACONMISSION_H

#include "gom/non_game_base.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "fun_runtime/vector.h"
#include "AI/cHeliCallZone.h"
#include "AI/cMissionActivationCylinder.h"
#include "AI/cBreachHole.h"
#include <list>

namespace Prop { class cProp; }
namespace unknown { class cLaunchPadLocation; }

namespace AI
{
    class cAgencyTowerSegmentMission;
    class cBeaconMission;

    // CD2 helpers whose bodies are emitted by other objects (descriptive names ours; the call sites and CD2's bytes at
    // these addresses are the evidence).
    // 0x822E2110: ResetMission and NotifyDeliveryDrop call it with the state to replicate before the pending state.
    void Ext_822E2110(cBeaconMission *pThis, unsigned char nMissionState);
    // 0x824674D0: distance test from the local player to m_pBeaconTargetSpawnPoint (22500 = 150 squared).
    bool Ext_824674D0(const cBeaconMission *pThis);

    class cBeaconMission : public AI::cMission
    {
    public:
        // RuffKing's mission states.
        enum etBeaconMissionState
        {
            eBMS_Blocked = 0,
            eBMS_Direction_Start,
            eBMS_Direction_Follow,
            eBMS_Ready,
            eBMS_WaitingForStartDelivery,
            eBMS_EnRoute,
            eBMS_Pending_Dropping,
            eBMS_Dropping,
            eBMS_RaisingWFDRT,
            eBMS_ChargingBeacon,
            eBMS_ChargingSWGT,
            eBMS_SWGTCollapse,
            eBMS_ExplosionInitialShockwave,
            eBMS_ExplosionExpandingUVSPhere,
            eBMS_ExplosionCooldown,
            eBMS_Complete,
            eBMS_AbortDelivery,
            eBMS_Pending_Failed,
            eBMS_Failed,
            eBMS_BeaconDestroyed,
            eBMS_Resetting,
            eBMS_Pending_Ready,
            eBMS_NumStates,
        };
        // RuffKing's replicated fields after cMission's four; ReplicateInitialFields (0x82464868) and ReplicateFields
        // (0x824648D0) send the two, and GetMaxReplicatedFields (CD2's shared `return 6`, 0x825CCEB0) counts them.
        enum etReplicatedFields
        {
            eRF_BreachHoleStates = 4,
            eRF_CurrentStageSharedStart = 5,
            eRF_NumEvents = 6,
        };
        // RuffKing's typedef (a cList there, std::list with the shared allocator slot here: 12 bytes).
        typedef std::list<cBreachHole *, Fun_Runtime::cAllocator<cBreachHole *> > vBreachHole;
        // CD2's load/save table overrides Save with 0x82465088.
        virtual void Save(SaveGame::cSaveStream *);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcBeaconMissionClass;

        cBeaconMission();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // CD2: cBeaconMission's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void Activate(); // cRegisteredClass 2: 0x8248A0C8 (folded with cPebbleDashMission's identical body)
        virtual void Deactivate(); // cRegisteredClass 3: 0x82464F08
        virtual void ResetMission(); // cRegisteredClass 4: 0x82468328
        virtual void NotifySquadDead(Activity::cSquadSpawnPoint *); // cRegisteredClass 5: 0x82467EF0
        virtual void TickUpdate(float); // cRegisteredClass 8: 0x82325D48
        virtual void OnMissionCriticalPropDestroyed(AI::cMissionCriticalPropSpawnPoint *); // cRegisteredClass 11: 0x824685C0
        virtual void OnMissionCriticalPropDetached(AI::cMissionCriticalPropSpawnPoint *); // cRegisteredClass 13: 0x8226FEB0
        virtual void OnClientMissionStateNotification(unsigned char,unsigned char); // cRegisteredClass 15: 0x82464F60
        virtual bool ArePrerequisitesComplete() const; // cRegisteredClass 23: 0x8246E5E8
        virtual bool IsLocalPlayerNearby() const; // cRegisteredClass 24: 0x82467BC0
        virtual void NotifyDeliveryStart(int); // cRegisteredClass 25: 0x82467B10
        virtual void NotifyDeliveryDrop(bool); // cRegisteredClass 26: 0x82467B30
        virtual void NotifyDeliveryFinish(bool); // cRegisteredClass 27: 0x82467B90
        virtual void InitReplication(); // cRegisteredClass 37: 0x82464728
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x82464868
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x824648D0
        // RuffKing's inline; CD2 folds it with cTacticalObjective's and Audio::cGameObject::RetType (0x825CCEB0).
        virtual unsigned int GetMaxReplicatedFields() const { return eRF_NumEvents; } // cReplicatedClass 23
    protected:
        virtual void OnLeaveMissionState(unsigned char); // cRegisteredClass 29: 0x823BFFD8
        virtual void OnEnterMissionState(unsigned char); // cRegisteredClass 31: 0x82465FE8
        virtual void OnLeaveGlobalMissionState(AI::cMission::etGlobalMissionState); // cRegisteredClass 32: 0x82464E80
        virtual void OnEnterGlobalMissionState(AI::cMission::etGlobalMissionState); // cRegisteredClass 33: 0x82464CE8
        virtual void GetSaveStateForMissionState(unsigned char &,unsigned char &); // cRegisteredClass 36: 0x822607C8
        // CD2: cBeaconMission's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void TermReplication(); // cRegisteredClass 38: 0x82242398
        // cLoadSaveObject table 0x821040B4 (at +0x260): slot 0. RuffKing declares the override.
        virtual void Load(SaveGame::cLoadStream *pStream);
        // RuffKing's names; CD2 0x82467D80 and 0x823BD500 (Load calls both).
        void SetBeaconZones(int numDaysPassed);
        void LinkToTrafficZones();
        // RuffKing's name; CD2 0x82468210 switches every jump-pad location's pad on or off.
        void TickJumpPadActivation();
        // CD2 0x824675D8: loops the containment zones and tests each one's IsWithin.
        bool IsPosInMissionZone(Fun_Runtime::Vec3 vTestPos);
        // RuffKing's name; CD2 0x82467648.
        bool IsLocalPlayerInContainmentZone();
    protected:
        // RuffKing's first cBeaconMission fields (cBeaconMission.h) at CD2's offsets: NotifySquadDead (0x82467EF0) counts
        // 0x3CA. Size 0x2300 from CD2's registrar; RuffKing's class is smaller, so the rest is not modelled.
        unsigned int m_unmodelled3C0;
        unsigned short m_nNumAUMissions;
        unsigned short m_nNumAUMissionsCompleted;
        unsigned short m_nNumInitialSquads;
        unsigned short m_nNumInitialSquadsDead;
        // RuffKing's next fields, at its offsets: NotifyDeliveryStart (0x82467B10) stores m_nHeliID at 0x3D4.
        unsigned int m_nBeaconToDeliver;                                // 0x3CC
        Prop::cProp *m_pDeliveryBeacon;                                 // 0x3D0
        unsigned int m_nHeliID;                                         // 0x3D4
        unsigned int m_nBreachHoleStates;                               // 0x3D8
        cAgencyTowerSegmentMission *m_pTowerMission;                    // 0x3DC
        cMissionCriticalPropSpawnPoint *m_pBeaconTargetSpawnPoint;      // 0x3E0
        cMissionCriticalPropSpawnPoint *m_pSWGTTargetSpawnPoint;        // 0x3E4
        // RuffKing's names; InitReplication (0x82464728) calls InitReplication (slot 11) on each.
        cMissionCriticalPropSpawnPoint *m_pWFDRTTargetSpawnPoint;       // 0x3E8
        cMissionCriticalPropSpawnPoint *m_apShieldPanelSpawnPoints[4];  // 0x3EC
        unsigned char m_unmodelled3FC[0xB18 - 0x3FC];
        // RuffKing's m_nMissionStateSharedStartTime (0xAC8 there; CD2 is +0x50): ReplicateInitialFields (0x82464868)
        // sends it as replicated field 5, next to m_nBreachHoleStates as field 4.
        unsigned int m_nMissionStateSharedStartTime;                    // 0xB18
        // RuffKing's, after it (0xACC there): ReplicateFields sets it when the replicated start time changes.
        bool m_bNeedsStateStartTimeUpdate;                              // 0xB1C
        unsigned char m_unmodelledB1D[0x1B30 - 0xB1D];
        // RuffKing's names; CD2's OnLeaveGlobalMissionState (0x82464E80) hides the call zone at 0x1B30 and stops the
        // containment zones of the vector at 0x224C.
        cHeliCallZone *m_pActivationZone;                               // 0x1B30
        // RuffKing's next fields (0x1AE4.. there); CD2's Load (0x82464FB0) reads the five words and tests the two flags.
        float m_fLastMissionPhase;                                      // 0x1B34
        float m_fMissionCompletePhase;                                  // 0x1B38
        int m_nNumDaysPassed;                                           // 0x1B3C
        int m_nPhase2SpecialCaseSpawnSkip;                              // 0x1B40
        int m_nPhase3SpecialCaseExtraDay;                               // 0x1B44
        bool m_validLoadedData;                                         // 0x1B48
        bool m_zonesInitialised;                                        // 0x1B49
        // RuffKing's m_nDaysToReset and m_vAffectedZones; CD2's SetBeaconZones (0x82467D80) reads 0x1B4C for the
        // second density argument and walks the GUID vector at 0x1B54..0x1B58.
        int m_nDaysToReset;                                             // 0x1B4C
        Fun_Runtime::cVector<RWS::RWSGUID> m_vAffectedZones;            // 0x1B50
        unsigned char m_unmodelled1B60[0x1B94 - 0x1B60];
        // RuffKing's m_vBreachHoles (0x1B44 there, +0x50 as the fields above); ReplicateFields (0x824648D0) walks it.
        vBreachHole m_vBreachHoles;                                     // 0x1B94
        // RuffKing's m_vJumpPads and m_bJumpPadsActive (0x1B50/0x1B5C there); CD2's TickJumpPadActivation
        // (0x82468210) walks the list at 0x1BA0 and toggles the flag at 0x1BAC.
        typedef std::list<unknown::cLaunchPadLocation *, Fun_Runtime::cAllocator<unknown::cLaunchPadLocation *> > tJumpPadList;
        tJumpPadList m_vJumpPads;                                       // 0x1BA0
        bool m_bJumpPadsActive;                                         // 0x1BAC
        bool m_bIsInside;                                               // 0x1BAD
        unsigned char m_unmodelled1BAE[0x1CDC - 0x1BAE];
        // RuffKing's m_bLocalPlayerInMissionArea; IsLocalPlayerNearby (0x82467BC0) reads it at CD2's 0x1CDC.
        bool m_bLocalPlayerInMissionArea;                               // 0x1CDC
        unsigned char m_unmodelled1CDD[0x224C - 0x1CDD];
        Fun_Runtime::cVector<cMissionActivationCylinder *> m_vContainmentZones;    // 0x224C
        unsigned int m_unmodelled225C[(0x2300 - 0x225C) / 4];
        CD2_LAYOUT_CHECKS(cBeaconMission,
            CD2_OFFSET(cBeaconMission, m_nNumInitialSquadsDead, 0x3CA)
            CD2_OFFSET(cBeaconMission, m_nHeliID, 0x3D4)
            CD2_OFFSET(cBeaconMission, m_pSWGTTargetSpawnPoint, 0x3E4)
            CD2_OFFSET(cBeaconMission, m_pWFDRTTargetSpawnPoint, 0x3E8)
            CD2_OFFSET(cBeaconMission, m_apShieldPanelSpawnPoints, 0x3EC)
            CD2_OFFSET(cBeaconMission, m_nMissionStateSharedStartTime, 0xB18)
            CD2_OFFSET(cBeaconMission, m_bNeedsStateStartTimeUpdate, 0xB1C)
            CD2_OFFSET(cBeaconMission, m_nDaysToReset, 0x1B4C)
            CD2_OFFSET(cBeaconMission, m_vAffectedZones, 0x1B50)
            CD2_OFFSET(cBeaconMission, m_vBreachHoles, 0x1B94)
            CD2_OFFSET(cBeaconMission, m_pActivationZone, 0x1B30)
            CD2_OFFSET(cBeaconMission, m_nNumDaysPassed, 0x1B3C)
            CD2_OFFSET(cBeaconMission, m_zonesInitialised, 0x1B49)
            CD2_OFFSET(cBeaconMission, m_bLocalPlayerInMissionArea, 0x1CDC)
            CD2_OFFSET(cBeaconMission, m_vContainmentZones, 0x224C)
            CD2_SIZE(cBeaconMission, 0x2300))
    };
}

#endif

