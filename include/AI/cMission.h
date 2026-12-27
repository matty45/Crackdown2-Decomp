// STAND-IN: RuffKing cMission derives from cMissionBase. CD2 constructor 0x824592E8
// calls 0x8245A748 first; descriptor 0x82459250 names cMission (complete size 0x3C0).
// Fields beyond the known interfaces are not modelled; this is not an allocation layout.
#ifndef AI_CMISSION_H
#define AI_CMISSION_H
#include "AI/cMissionBase.h"
#include "AI/cMissionCompletionZone.h"
#include "AI/cMissionManager.h"
#include "AI/cMissionTier.h"
#include "AI/cSecondaryObjectivesInfo.h"
#include "Editor/guid_event_handler.h"
#include <list>
#include "fun_runtime/allocator.h"
#include "GangManager/tARZoneData.h"
#include "GangManager/cAgressiveResponseManager.h"
namespace AI
{
    // 0x8264FA50 (name from its address): a 5000 ms game-time test on one of the time manager's records. Its body never
    // reads r3, and cMission::SetGlobalMissionState (0x82459A60) calls it without setting one; a completed mission skips
    // its completion VOA (and cAUMission its extra bookkeeping) while the test reports recent activity.
    bool Ext_8264FA50();

    class cMission : public cMissionBase
    {
    public:
        enum etGlobalMissionState
        {
            eGMS_Uncompletable = 0,
            eGMS_Incomplete = 1,
            eGMS_Complete = 2,
            eGMS_NumStates = 3,
            eGMS_Invalid = 3
        };
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's attribute IDs; CD2's HandleAttributes (0x824596C8) switches over these four.
        enum LoadParameterTypes
        {
            CMD_CriticalProps = 0,
            CMD_AssociatedARZones = 1,
            CMD_MissionLocName = 2,
            CMD_SecondaryObjectives = 3
        };
        // RuffKing names these overrides; CD2 primary slots 0/1 read 0x8381C38C.
        static const Fun_Runtime::cClass *ms_pcMissionClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        cMission();
        virtual ~cMission();
        // Overrides named by the reference mission interface.
        virtual bool IsOwnedLocally();
        // RuffKing's override; CD2's table 0x82102DC8 (installed by the constructor at 0x82459328) holds 0x82709328 in
        // cReplicatedClass slot 3, where cReplicatedClass's own table 0x82157920 holds 0x8282DC30.
        virtual void CalculateLOD(int);
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const;
        virtual unsigned int GetMaxReplicatedFields() const;
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x8245A230
        virtual void ReplicateFields();
        // Reference override; CD2 primary slot 16 updates the blocked-node bit mask.
        virtual void OnSquadGroupBlockedMessage(bool bGroupBlocked, unsigned char nNodeID); // cReplicatedClass 9: CD2 0x82459EB8
        virtual unsigned int GetNumObjectIDBits() const; // cReplicatedClass 16: 0x8288AD98
        virtual void TickUpdate(float);
        virtual void ResetMission();
        // RuffKing's override; CD2's attribute-handler table 0x82102E28 holds 0x824596C8 in slot 1, which calls
        // cMissionBase's body first.
        virtual void HandleAttributes(const RWS::CAttributePacket &attr);
        // RuffKing's name and signature; CD2 0x82459BE0, called by cTacticalObjective::NotifyDeliveryStart.
        void SetMissionState(unsigned char nMissionState, bool bAllowAutoSave);
        // RuffKing's name and signature; CD2 0x82459F08, which cCellStrongholdMission::TickUpdate (0x824750A0) calls
        // first, as RuffKing's does.
        void TickSquadSwitch(float dT);
        // RuffKing name/signature; CD2 0x82459A60 updates the global state and invokes its callbacks.
        void SetGlobalMissionState(etGlobalMissionState, bool bAutoSave);
        // RuffKing name; CD2 0x8245A1A0 scans the completion mask and the info's objective array in place.
        cSecondaryObjectivesInfo::eObjectiveType RetFirstUncompletedSecondaryObjective() const;
        // RuffKing's names and signatures (out of line there); CD2 has no copy of these two: SetAssociatedZonesEnabled
        // (0x8245A390) expands both, looking each zone up by GUID once, then counting its enabled links.
        GangManager::tARZoneData *RetAssociatedARZone(unsigned int nIdx)
        {
            if (m_nNumAssociatedARZones > 0 && nIdx <= m_nNumAssociatedARZones && !m_apAssociatedARZone[nIdx])
                m_apAssociatedARZone[nIdx] = GangManager::cAgressiveResponseManager::RetAgressiveResponseManager()->
                    RetZoneDataForGuid(m_aAssociatedZoneGUIDs[nIdx]);
            return m_apAssociatedARZone[nIdx];
        }
        void TrySetZoneEnabled(unsigned int zoneIdx, bool bEnabled)
        {
            GangManager::tARZoneData *pZone = RetAssociatedARZone(zoneIdx);
            if (pZone)
            {
                int nLinks;
                if (bEnabled)
                {
                    pZone->m_bEnabled = true;
                    nLinks = pZone->m_nEnabledLinks + 1;
                }
                else
                {
                    nLinks = pZone->m_nEnabledLinks - 1;
                    if (nLinks <= 0)
                    {
                        nLinks = 0;
                        pZone->m_bEnabled = false;
                    }
                }
                pZone->m_nEnabledLinks = nLinks;
                m_abAssociatedZonesEnabled[zoneIdx] = bEnabled;
            }
        }
        // RuffKing's name; CD2 0x8245A390, called by cDocksMission's Activate/Deactivate.
        void SetAssociatedZonesEnabled(bool bEnabled);
        // Descriptive names ours. CD2 0x8248CF1C sets the completion flag after
        // completing a tactical objective; 0x8248CFFC sets the reset flag after
        // ResetMission. A true flag propagates to parents and clears the other.
        void SetCompletionFlag(bool value);
        void SetResetFlag(bool value);
        // CD2's cMission table (0x82102D28) holds its own Activate (0x82459568) and Deactivate (0x82459618) in slots 2
        // and 3; the missions' overrides call them.
        virtual void Activate();
        virtual void Deactivate();
        // Primary slots 17..38 in RuffKing's order, without its debug-only CompleteMission: CD2's mission tables
        // have RetClassName at 17 and Destruct at 18 (RuffKing 20/21), and cTacticalObjective's overrides fall on
        // IsComplete 20, IsLocalPlayerNearby 24, the delivery notifications 25..27, the mission-state handlers
        // 29..33 and GetSaveStateForMissionState/InitReplication/TermReplication 36..38 (39 slots in all).
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual void EnableCompletion();
        virtual bool IsComplete() const;
        // RuffKing's (out of line there, 0x8239B600); CD2 expands it into cTrainingMission::IsInTraining (0x824852C8).
        bool IsInCurrentTier() const
        {
            const cMissionTier *pTier = cMissionManager::ms_pMissionManager->RetCurrentMissionTier();
            return pTier && m_nMissionTier == pTier->RetMissionTierIndex();
        }
        virtual bool IsCompletable() const;
        virtual void OnChildMissionCompleted(cMission *);
        virtual bool ArePrerequisitesComplete() const;
        virtual bool IsLocalPlayerNearby() const;
        virtual void NotifyDeliveryStart(int);
        virtual void NotifyDeliveryDrop(bool);
        virtual void NotifyDeliveryFinish(bool);
    protected:
        virtual void TriggerCompletionVOA();
        virtual void OnLeaveMissionState(unsigned char);
        virtual void OnTransitionMissionState(unsigned char);
        virtual void OnEnterMissionState(unsigned char);
        virtual void OnLeaveGlobalMissionState(etGlobalMissionState);
        virtual void OnEnterGlobalMissionState(etGlobalMissionState);
        virtual void OnEnterComplete();
        virtual void OnMissionUnlocked();
        virtual void GetSaveStateForMissionState(unsigned char &, unsigned char &);
    public:
        // RuffKing's list types; its cList adds nothing to the std::list it derives from.
        typedef std::list<cMission *, Fun_Runtime::cAllocator<cMission *> > tMissionList;
        typedef std::list<cMissionCriticalPropSpawnPoint *, Fun_Runtime::cAllocator<cMissionCriticalPropSpawnPoint *> > tMCPropList;
        // RuffKing's (out of line there); CD2 expands it into AddChildMission.
        bool SetParentMission(cMission *pParentMission)
        {
            if (!m_pParentMission)
            {
                m_pParentMission = pParentMission;
                return true;
            }
            return false;
        }
        // RuffKing's; CD2 0x8245A470.
        bool AddChildMission(cMission *pChildMission);
        virtual void InitReplication();
        virtual void TermReplication();
        // cLoadSaveObject overrides: the table CD2's constructor installs at +0x260 (0x82104564) holds 0x82459CF0 and
        // 0x82459DC8; cPebbleDashMission, which overrides neither, has the same table.
        virtual void Load(SaveGame::cLoadStream *pStream);
        virtual void Save(SaveGame::cSaveStream *pStream);
    protected:
        // Fields in RuffKing's names and order (cMission.h); complete size 0x3C0 as CD2's descriptor gives.
        etGlobalMissionState m_eGlobalMissionState;
        float m_fSquadSwitchTimer;
        unsigned int m_SecondaryObjectiveCompletionStatus;
        bool m_bLocallyBlocked;
        unsigned short m_nBlockedNodes;
        tMissionList m_lChildMissions;
        cMission *m_pParentMission;
        tMCPropList m_lMissionCriticalProps;
        cMissionCompletionZone *m_pCompletionZone;
        unsigned char m_eMissionState;
        int m_nMissionTier;
        Editor::cGUIDEventHandler<cMission> m_EventHandler;
        RWS::RWSGUID *m_aAssociatedZoneGUIDs;
        GangManager::tARZoneData **m_apAssociatedARZone;
        bool *m_abAssociatedZonesEnabled;
        unsigned int m_nNumAssociatedARZones;
        unsigned int m_nLocNameID;
        cSecondaryObjectivesInfo *m_pSecondaryObjectivesInfo;
        bool m_bCompletionFlag; // Name ours; CD2 0x8245A4E8 stores this at +0x3B4.
        bool m_bResetFlag; // Name ours; CD2 0x8245A520 stores this at +0x3B5.
        CD2_LAYOUT_CHECKS(cMission,
            CD2_OFFSET(cMission, m_eGlobalMissionState, 0x350)
            CD2_OFFSET(cMission, m_pParentMission, 0x36C)
            CD2_OFFSET(cMission, m_eMissionState, 0x380)
            CD2_OFFSET(cMission, m_EventHandler, 0x388)
            CD2_OFFSET(cMission, m_pSecondaryObjectivesInfo, 0x3B0)
            CD2_OFFSET(cMission, m_bCompletionFlag, 0x3B4)
            CD2_OFFSET(cMission, m_bResetFlag, 0x3B5)
            CD2_SIZE(cMission, 0x3C0))
    };
}
#endif
