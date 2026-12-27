#include "AI/cMission.h"
// Mission base restored from the registered parent and reference hierarchy; instance fields remain incomplete.
#ifndef AI_CAGENCYTOWERSEGMENTMISSION_H
#define AI_CAGENCYTOWERSEGMENTMISSION_H

#include "gom/non_game_base.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"

namespace AI
{
    class cAgencyTowerSegmentMission : public AI::cMission
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcAgencyTowerSegmentMissionClass;

        cAgencyTowerSegmentMission();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // RuffKing's states; CD2's ResetMission (0x8245C798) returns to the first.
        enum etTowerMissionState
        {
            eTMS_TowerSegmentIsScaffolding = 0,
            eTMS_TowerSegmentIsPartiallyComplete = 1,
            eTMS_TowerSegmentIsComplete = 2,
            eTMS_DebugStateOffset = 3,
            eTMS_NumStates = 3,
        };
        // CD2: cAgencyTowerSegmentMission's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        // CD2 0x8245CB90 (out of line: the deleting destructor 0x8245C958 calls it; it unregisters the mission's event handlers
        // and destroys its members before ~cMission). Not written yet.
        virtual ~cAgencyTowerSegmentMission();
        virtual void Activate(); // cRegisteredClass 2: 0x8245CD58
        virtual void Deactivate(); // cRegisteredClass 3: 0x8245E238 (folded with cAUMission's identical body)
        virtual void ResetMission(); // cRegisteredClass 4: 0x8245C798
        virtual void TickUpdate(float); // cRegisteredClass 8: 0x8245D058
        virtual void TermReplication(); // cRegisteredClass 38: 0x8245CCF8
    protected:
        virtual void OnEnterMissionState(unsigned char); // cRegisteredClass 31: 0x8245CE08
        virtual void OnEnterGlobalMissionState(AI::cMission::etGlobalMissionState); // cRegisteredClass 33: 0x82580578
        virtual void OnEnterComplete(); // cRegisteredClass 34: 0x8245CF68
        // CD2: cAgencyTowerSegmentMission's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void InitReplication(); // cRegisteredClass 37: 0x8222D3C8
        virtual void HandleAttributes(const RWS::CAttributePacket &); // CAttributeHandler 1: 0x8225F448
    protected:
        // Size 0x710 from CD2's registrar (MakeNew allocates it); the fields after cMission are not modelled.
        unsigned int m_unmodelled3C0[(0x710 - 0x3C0) / 4];
        CD2_LAYOUT_CHECKS(cAgencyTowerSegmentMission, CD2_SIZE(cAgencyTowerSegmentMission, 0x710))
    };
}

#endif

