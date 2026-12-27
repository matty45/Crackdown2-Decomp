// Sim::cTimeOfDay (Crackdown 2): STAND-IN with CD2's base chain and selected own fields. RuffKing names. Evidence:
//   - m_fPhase (0x278; RuffKing 0x288): VFX::cAmbientVFXSpawner::CanSpawn (0x827F9840) reads ms_pInstance->m_fPhase,
//     and the
//     script method "RetPhase" (registered at 0x8239B390) is 0x823E7C40, which returns the float at 0x278.
//   - RetPhase's copy at 0x823E7C40 lies in cAiPlayer.cpp's range: the linker folded identical getters and kept the
//     copy from cAiPlayer's object, so src/AI/cAiPlayer.cpp defines it.
// g_cTimeOfDay is named after the type it is registered as ("cTimeOfDay", through 0x82772828; see AI/cAiPlayer.h).
// 0x82773C00 returns it: cTimeOfDay's RetScriptTypeRegistration, slot 1 of the cScriptHost table 0x82147930 that
// 0x82773FF4 installs. 0x82773C10..0x82773C30 return the
// AIE_TOD* registrars: slot 1 of those event classes' own tables.
// Constructor 0x82773F00 establishes CAttributeHandler +0, CEventHandler +0x18, cScriptHost +0x1C,
// cDebugPageHandler +0x38, cLoadSaveObject +0x3C, cReplicatedClass +0x40 and cNetRoleObject +0x270.
// The last base ends at +0x278, exactly where the phase starts. Its primary table 0x821478E4 has 13 slots:
// the 11 CAttributeHandler slots, RetClassName at 11 and Destruct at 12. Descriptor/factory size is 0x2B0.
#ifndef SIM_CTIMEOFDAY_H
#define SIM_CTIMEOFDAY_H

#include "rws/eventid.h"
#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "fun_runtime/scripthost.h"
#include "GDb/cDebugPageHandler.h"
#include "SaveGame/cLoadSaveObject.h"
#include "network/cReplicatedClass.h"
#include "network/netrole.h"
#include "fun_runtime/script_type_registrar.h"
#include "fun_runtime/multiset.h"
#include "Sim/cTODNotification.h"

namespace Sim
{
    class cTimeOfDay : public RWS::CAttributeHandler, public RWS::CEventHandler,
        public Fun_Runtime::cScriptHost, public GDb::cDebugPageHandler, public SaveGame::cLoadSaveObject,
        public cReplicatedClass, public Network::cNetRoleObject
    {
    public:
        cTimeOfDay(); // CD2 0x82773F00, called by MakeNew
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTimeOfDayClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 registered-class table 0x82147948 at +0x30 supplies these reference signatures.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        virtual void HandleEvents(RWS::CMsg &);
        // RuffKing's overrides: CD2's tables hold this class's code for them (primary 0x821478E4 slot 1: 0x82774960;
        // cLoadSaveObject table 0x8214795C: 0x8239B650, 0x82775630).
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual void Load(SaveGame::cLoadStream *pStream);
        virtual void Save(SaveGame::cSaveStream *pStream);
        // RuffKing's inline override; CD2's primary table 0x821478E4 slot 9 holds the shared return-true body 0x8288FB78.
        virtual bool HandleDataInNewDesignBuild() { return true; }
        // CD2's replicated-class table 0x82147968 supplies these formerly pure interface slots.
        virtual bool IsSequential() const;
        virtual bool IsOwnedLocally();
        virtual void SetPingedFieldStatesForNode(unsigned char);
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const;
        virtual unsigned int GetMaxReplicatedFields() const;
        // RuffKing's other replication overrides. Against cReplicatedClass's own table (0x82157920), CD2's 0x82147968
        // holds this class's code in slots 8, 12 and 13 (0x82775828, 0x827759B8, 0x827758C8) and, in slot 16, the
        // shared return-1 body 0x8288FB78 where the base has return 0.
        virtual void ReplicateInitialFields();
        virtual void ReplicateFieldsRead();
        virtual void ReplicateFieldsWrite();
        virtual unsigned int GetNumObjectIDBits() const;
        float m_fPhase;                         // 0x278
    private:
        // RuffKing name; CD2 Pause (0x82775600) saves the current phase at +0x27C.
        float m_fOldPhase;
        float m_fLastPhaseStep;
    public:
        // RetPeriod's folded CD2 copy (0x825EC2E8); RuffKing names this field at phase +0xC too.
        float m_fPeriod;
    private:
        // RuffKing names; CD2 console callback 0x82774798 toggles the force flag at +0x289.
        bool m_bActive;
        bool m_bForceUpdatePhaseStep;
        // RuffKing names and order, each RuffKing's offset less 0x10 as for the fields above. The destructor
        // (0x82774280) empties the notification set through its head at +0x2A8 and count at +0x2AC.
        float m_fDawn;
        float m_fDusk;
        float m_fThreeAM;
        float m_fNineAM;
        float m_fThreePM;
        float m_fNinePM;
        typedef Fun_Runtime::cMultiSet<cTODNotification> tTODs;
        tTODs m_TODs;
    public:
        static cTimeOfDay *ms_pInstance;

        virtual ~cTimeOfDay();
        // RuffKing's private event notifications; CD2 0x82775298 / 0x827753C0.
        void TriggerDawn();
        void TriggerDusk();
        float RetPhase();
        float RetPeriod();
        void SetPhase(float fPhase); // CD2 0x82774DF0, script method "SetPhase"
        void SetPeriod(float fPeriod); // CD2 0x82774D98, script method "SetPeriod"
        bool RemoveTimeOfDayEvent(unsigned int in_ID); // CD2 0x82775580, script method "RemoveTimeOfDayEvent"
        void Pause(bool); // CD2 script method 0x82775600; reference signature
        void UnPause(); // CD2 script method 0x82775620; sets the reference m_bActive flag
        // RuffKing's. The part of a day between two phases, 0 while the clock is paused; and the old phase moved to where it
        // is as far behind the new phase as it was behind the current one.
        float RetPhaseDelta(float fOld, float fNew);
        void FixupPhase(float fCurrentPhase, float fNewPhase);
        // RuffKing's (out of line there); CD2 has no copy: cAmbientEventMission::Activate (0x8248DEE0) expands it.
        bool IsDayTime() { return m_fPhase > m_fDawn && m_fPhase < m_fDusk; }
        // RuffKing's private inline test; CD2's SetPhase (0x82774DF0) expands it for the old and new phase.
        bool IsPhaseDayTime(float fPhase) const { return fPhase > m_fDawn && fPhase < m_fDusk; }
        void SetForceUpdatePhaseStep(bool force) { m_bForceUpdatePhaseStep = force; }
        bool RetForceUpdatePhaseStep() { return m_bForceUpdatePhaseStep; }

        CD2_LAYOUT_CHECKS(cTimeOfDay,
            CD2_SIZE(cTimeOfDay, 0x2B0)
            CD2_OFFSET(cTimeOfDay, m_fPhase, 0x278)
            CD2_OFFSET(cTimeOfDay, m_fOldPhase, 0x27C)
            CD2_OFFSET(cTimeOfDay, m_fPeriod, 0x284)
            CD2_OFFSET(cTimeOfDay, m_bActive, 0x288)
            CD2_OFFSET(cTimeOfDay, m_bForceUpdatePhaseStep, 0x289)
            CD2_OFFSET(cTimeOfDay, m_fDawn, 0x28C)
            CD2_OFFSET(cTimeOfDay, m_fNinePM, 0x2A0)
            CD2_OFFSET(cTimeOfDay, m_TODs, 0x2A4))
    };

    // Console callback name and signature from RuffKing; CD2 registers it at 0x82774944.
    void TODForceUpdatePhase(void *, wchar_t *);

    // RuffKing's E3 debug phase. TODE3Advance (CD2 0x82774748) reads it; the out-of-line E3 helper
    // (CD2 0x823B4270, RuffKing's DoTODSetE3Phase) writes it. CD2's copy is at 0x83097694.
    extern float gs_fPhase;
    // RuffKing's E3 phase helper; its CD2 body 0x823B4270 lies outside this file's range.
    void DoTODSetE3Phase(int timeIndex);
}

extern Fun_Runtime::cScriptTypeRegistrar<Sim::cTimeOfDay> g_cTimeOfDay;

// RuffKing's time-of-day messages, defined in cTimeOfDay.cpp (dawn, then dusk 8 bytes on). CD2's cLandVehicle and
// cHelicopter destructors (0x826C2458, 0x826B9DE0) unlink 0x83851868 and then 0x83851860, as RuffKing's unlink dusk
// and then dawn.
extern RWS::CEventId iMsgTODDawn;
extern RWS::CEventId iMsgTODDusk;

#endif // SIM_CTIMEOFDAY_H
