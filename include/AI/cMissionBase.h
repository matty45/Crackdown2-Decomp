// STAND-IN: standalone mission-framework interfaces and order from RuffKing cMissionBase.h.
// CD2 constructor 0x8245A748 uses replication at +0x10, net role at +0x240,
// attributes at +0x248 and save/load at +0x260. This is not a cNonGameBase-derived GOM entity.
// Instance fields after these interfaces are unrecovered; sizeof is not an allocation layout.
#ifndef AI_CMISSIONBASE_H
#define AI_CMISSIONBASE_H
#include "fun_runtime/class.h"
#include "Network/cReplicatedClass.h"
#include "Network/netrole.h"
#include "rws/systemcommands.h"
#include "rws/attributes.h"
#include "rws/dynamicallocationpolicy.h"
#include "SaveGame/cLoadSaveObject.h"
#include "fun_runtime/allocator.h"
#include <list>
namespace Activity { class cSquadSpawnPoint; }
namespace Damage { class cDamage; }
namespace AI
{
    class cMissionCriticalPropSpawnPoint;

    class cMissionBase : public Fun_Runtime::cRegisteredClass, public cReplicatedClass,
        public Network::cNetRoleObject, public RWS::CSystemCommands, public RWS::CAttributeHandler,
        public RWS::DynamicAllocationPolicy, public SaveGame::cLoadSaveObject
    {
    public:
        // CD2 0x8245A6A8 names the runtime class; constructor ABI takes only this.
        static Fun_Runtime::cClass &StaticCreateClass();
        // RuffKing's squad groups; cDocksMission::Activate (0x82474668) activates eSG_B.
        enum etSquadGroup
        {
            eSG_A = 0,
            eSG_B = 1,
            eSG_C = 2,
            eSG_D = 3,
            eSG_E = 4,
            eSG_F = 5,
            eSG_G = 6,
            eSG_H = 7,
            eSG_I = 8,
            eSG_J = 9,
            eSG_K = 10,
            eSG_L = 11,
            eSG_NumGroups = 12,
            eSG_None = 12,
        };
        // RuffKing's name; CD2 0x8245A9B8 (outside the scaffolded files).
        void SetSquadGroup(etSquadGroup eGroupToActivate);
        // RuffKing's name; CD2 0x8245AA70 (outside the scaffolded files).
        void ActivatePendingSquadGroup();
        cMissionBase();
        virtual ~cMissionBase();
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual bool IsSequential() const;
        virtual void SetPingedFieldStatesForNode(unsigned char);
        // Primary slots 2..16 (after cRegisteredClass's RetClass/IsA), in RuffKing's order. CD2's mission tables
        // (cTacticalObjective 0x820073D8, cCellStrongholdMission 0x82007478) agree up to slot 16; CD2 has none of
        // RuffKing's three debug-page virtuals (DebugPageEnter, RenderDebugPage, RetMenuText) after them.
        // Inline: CD2's bodies (0x82458C30, 0x82458C40) only set m_bActive, and cAmbientEventMission::Deactivate
        // (0x8248DFA0) expands the base's call, as RuffKing's does.
        virtual void Activate() { m_bActive = true; }
        virtual void Deactivate() { m_bActive = false; }
        virtual void ResetMission() = 0;
        virtual void NotifySquadDead(Activity::cSquadSpawnPoint *);
        virtual void NotifySquadDelete(Activity::cSquadSpawnPoint *);
        virtual void NotifySquadSpawn(Activity::cSquadSpawnPoint *);
        virtual void TickUpdate(float) = 0;
        // Inline: CD2's body (0x8245AB70) returns m_nMissionIndex, and cAmbientEventMission::RetMissionID (0x8248DD70)
        // expands RuffKing's call to it.
        virtual unsigned short RetMissionID() const { return m_nMissionIndex; }
        virtual void OnMissionCriticalPropTakeDamage(cMissionCriticalPropSpawnPoint *, Damage::cDamage &);
        virtual void OnMissionCriticalPropDestroyed(cMissionCriticalPropSpawnPoint *);
        virtual void OnMissionCriticalPropUsed(cMissionCriticalPropSpawnPoint *, unsigned char);
        virtual void OnMissionCriticalPropDetached(cMissionCriticalPropSpawnPoint *);
        virtual void OnMissionCriticalPropApproachedByLocalPlayer(cMissionCriticalPropSpawnPoint *);
        virtual void OnClientMissionStateNotification(unsigned char, unsigned char);
        virtual void OnSquadGroupBlockedMessage(bool, unsigned char);
        // CAttributeHandler slot 6: every mission's attribute-handler table (cMission's 0x82102E28, cPebbleDashMission's
        // 0x82105810, ...) holds 0x82458C20 there, ahead of cMission's code.
        virtual Fun_Runtime::RetVal Term();
        // RuffKing's pure virtual with a body: cMissionBase's attribute-handler table (0x82102F40, installed by the
        // constructor) holds _purecall in slot 1, and the body (CD2 0x8245AB78, outside the scaffolded files) is only
        // called directly, by cMission's (0x824596C8) and cAmbientEventMission's (0x8248DFC0) overrides.
        virtual void HandleAttributes(const RWS::CAttributePacket &attr) = 0;
        // cLoadSaveObject's pure slots, overridden as in RuffKing (its Load inline): the constructor (0x8245A748)
        // installs the cLoadSaveObject table 0x82155B70, which holds the shared empty function 0x82580578 in both.
        virtual void Load(SaveGame::cLoadStream *) {}
        virtual void Save(SaveGame::cSaveStream *) {}
    protected:
        // Fields in RuffKing's names and order (cMissionBase.h, 0x350 bytes); RuffKing's cMission ends at 0x3C0 like
        // CD2's, and its derived missions' fields fall at CD2's offsets (cFinalMission 0x3C5, cBeaconMission 0x3CA).
        // RuffKing's cList, here the std::list with the shared 4-byte allocator slot (12 bytes) it derives from.
        typedef std::list<Activity::cSquadSpawnPoint *, Fun_Runtime::cAllocator<Activity::cSquadSpawnPoint *> > tSquadSpawnPointList;
        tSquadSpawnPointList m_lSquadGroups[eSG_NumGroups];
        int m_eActiveSquadGroup;                // etSquadGroup
        int m_eSquadGroupToActivate;            // etSquadGroup
        bool m_bActive;
        unsigned short m_nMissionIndex;
        unsigned int m_strName[7];              // RuffKing: Fun_Runtime::cString; not modelled
        unsigned int m_strWwiseName[7];         // RuffKing: Fun_Runtime::cStringc; not modelled
        int m_eLocation;                        // etMissionLocation
        float m_fSpawnDoorDistance;
        bool m_bUseSpawnDoorDistance;
        bool m_bUseSquadGroupTransitionManagement;
        // CD2 omits the reference debug-selection bytes. TickSquadSwitch at
        // 0x82459F1C and initial replication at 0x8245A2A8 read this at +0x346.
        bool m_bSquadSwitchBlocked;
        CD2_LAYOUT_CHECKS(cMissionBase,
            CD2_OFFSET(cMissionBase, m_eNetRole, 0x244)
            CD2_OFFSET(cMissionBase, m_Flags, 0x24C)
            CD2_OFFSET(cMissionBase, m_lSquadGroups, 0x268)
            CD2_OFFSET(cMissionBase, m_bActive, 0x300)
            CD2_OFFSET(cMissionBase, m_nMissionIndex, 0x302)
            CD2_OFFSET(cMissionBase, m_eLocation, 0x33C)
            CD2_OFFSET(cMissionBase, m_bSquadSwitchBlocked, 0x346)
            CD2_SIZE(cMissionBase, 0x350))
    };
}
#endif
