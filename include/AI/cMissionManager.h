// AI::cMissionManager (Crackdown 2): STAND-IN for its mission vectors. RuffKing's bases (cLoadSaveObject and
// cDebugPageHandler, one vptr each) are followed in CD2 by the mission vector at +8: cAmbientEventMission::RetMissionID
// (0x8248DD70) reads its begin and end at +0xC/+0x10 where RuffKing's reads m_vMissions (+0x30 there, after debug
// fields CD2 does not have). RuffKing's m_vAmbientMissions follows it (+0x40 there, +0x18 in CD2: the expanded
// RegisterAmbientEventMission in cAmbientEventMission::HandleAttributes, 0x8248DFC0, pushes onto +0x18 and reads
// +0x1C/+0x20). The rest of the manager is not modelled.
#ifndef AI_CMISSIONMANAGER_H
#define AI_CMISSIONMANAGER_H

#include "cd2/layout.h"
#include "fun_runtime/vector.h"
#include "GDb/cDebugPageHandler.h"
#include "SaveGame/cLoadSaveObject.h"
#include "AI/cAmbientEventMission.h"

namespace AI
{
    class cMissionBase;
    class cMission;
    class cMissionTier;

    class cMissionManager : public SaveGame::cLoadSaveObject, public GDb::cDebugPageHandler
    {
    public:
        // RuffKing's name; CD2 0x838009CC.
        static cMissionManager *ms_pMissionManager;
        // RuffKing's (out of line there, 0x823F2C50, with a debug assert that the ID fits a byte); CD2 has no copy:
        // cAmbientEventMission::HandleAttributes (0x8248DFC0) expands it.
        unsigned short RegisterAmbientEventMission(cAmbientEventMission *pMission)
        {
            m_vAmbientMissions.push_back(pMission);
            return m_vAmbientMissions.size() - 1;
        }
        // RuffKing's names and signatures. CD2 0x8248C140 counts the mission's kind, appends it to m_vMissions and
        // returns its index (cMission::HandleAttributes, 0x824596C8, stores it as the mission index); 0x8248C758 is
        // called by cMission::SetGlobalMissionState (0x82459A60) for a completed mission and reads its tier.
        unsigned short RegisterMission(cMission *pMission);
        void OnMissionComplete(cMission *pMission);
        // RuffKing's name; CD2 0x8248C708: the ambient missions' IDs follow those of m_vMissions.
        cMissionBase *RetMission(unsigned int nMissionID) const;
        // RuffKing's name. CD2 0x8248CA00 takes only the mission and the flag; RuffKing's is a member that never uses
        // the manager. Static is ours.
        static void NetSendSquadGroupBlockedMesage(cMissionBase *pMission, bool bGroupBlocked);
        // RuffKing's name (private there, 404 bytes); CD2 0x8248CC68 (400 bytes) takes only the manager, recomputes the
        // current mission from the tiers' missions, and is also called by 0x8248C758 and cMissionTier::HandleAttributes.
        void UpdateMissionProgressionStatus();
        // RuffKing's name.
        const cMissionTier *RetCurrentMissionTier() const { return m_pCurrentMissionTier; }
        Fun_Runtime::cVector<cMissionBase *> m_vMissions;
    private:
        Fun_Runtime::cVector<cMissionBase *> m_vAmbientMissions;
        // RuffKing's members and order, 0x28 below its offsets: CD2's RegisterMission (0x8248C140) counts at +0x28 and
        // cTrainingMission::IsInTraining (0x824852C8) reads the current tier at +0x44.
        unsigned char m_nTotalAUMissions;
        unsigned char m_nTotalBreachMissions;
        unsigned char m_nTotalTacticalObjectiveMissions;
        unsigned char m_nTotalBeaconMissions;
        unsigned char m_nTotalBeaconMissionsHopeSprings;
        unsigned char m_nTotalBeaconMissionsGreenBay;
        unsigned char m_nTotalBeaconMissionsUnityHeights;
        bool m_bRaceTriggersUnlocked;
        bool m_bRoadRaceTriggersUnlocked;
        Fun_Runtime::cVector<cMissionTier *> m_vMissionTiers;
        cMissionTier *m_pCurrentMissionTier;

        CD2_LAYOUT_CHECKS(cMissionManager,
            CD2_OFFSET(cMissionManager, m_vMissions, 8)
            CD2_OFFSET(cMissionManager, m_vAmbientMissions, 0x18)
            CD2_OFFSET(cMissionManager, m_nTotalAUMissions, 0x28)
            CD2_OFFSET(cMissionManager, m_vMissionTiers, 0x34)
            CD2_OFFSET(cMissionManager, m_pCurrentMissionTier, 0x44))
    };
}

#endif // AI_CMISSIONMANAGER_H
