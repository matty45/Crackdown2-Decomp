// CD2 constructor 0x824CCBE8 confirms this behaviour-base chain; remaining instance fields are incomplete.
#include "AI/NPCBehaviour.h"
#include "gom/object_prototype.h"
#ifndef AI_CAMBIENTTRAFFICBEHAVIOUR_H
#define AI_CAMBIENTTRAFFICBEHAVIOUR_H

#include "gom/non_game_base.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"

namespace AI
{
    class cAIEventSubscription;

    class cAmbientTrafficBehaviour : public AI::NPCBehaviour
    {
    public:
        // CD2 spawning initializer 0x82F99950 names placement factory 0x824ccab8.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcAmbientTrafficBehaviourClass;

        cAmbientTrafficBehaviour();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;

    public:
        // CD2 table 0x8200B758 differs from NPCBehaviour at these inherited slots.
        virtual void OnEnter(); // slot 68: 0x8222D910
        virtual void OnExit(); // slot 69: 0x824CD380
        virtual void Update(float fDeltaTime); // slot 71: 0x82370AD0
        virtual void OnDied(CHARACTER::cCharacter *, cAIEvent *); // slot 79: 0x824CD338
        // CD2's secondary tables (0x8210BA4C, 0x8210BA64) differ from NPCBehaviour's at these slots; RuffKing's class
        // overrides HandleEvents too.
        virtual void HandleEvents(RWS::CMsg &); // CEventHandler 5: 0x824CCF08
        virtual void Notify(cAIEvent *pEvent); // cScriptHost slot 2: 0x8222DBC8
    private:
        // Descriptive name is ours: CD2 0x824CD248 releases seven event
        // subscriptions, then unlinks this behaviour's two message registrations.
        void UnregisterEvents();

        // CD2 constructor 0x824CCBE8 stores 1 (idle) here and clears the day/night flag.
        enum eSubState
        {
            eSubNull = 0,
            eSubIdle,
            eSubDrivingTraffic,
            eSubRagingOutsideOfCar,
            eSubWandering,
            eSubBackupWandering,
            eSubTryingToGetBackIntoVehicle,
            eSubBailForFlee,
            eSubFlee,
            eSubDriveFleeingDanger,
            eDead,
            eSubNumStates,
        };

        int m_eState;               // 0xC0 (constructor stores 1)
        bool m_bIsNight;            // 0xC4 (HandleEvents: dawn clears, dusk sets)
        unsigned int m_nInitialEdge; // 0xC8 (constructor stores -1)
        unsigned char m_unmodelledCC[0xE4 - 0xCC]; // state timer and the vehicle safe pointer live here
        cAIEventSubscription *m_pUnknownE4; // subscriptions UnregisterEvents releases
        cAIEventSubscription *m_pUnknownE8;
        cAIEventSubscription *m_pUnknownEC;
        cAIEventSubscription *m_pUnknownF0;
        unsigned char m_unmodelledF4[0x110 - 0xF4];
        cAIEventSubscription *m_pUnknown110;
        cAIEventSubscription *m_pUnknown114;
        cAIEventSubscription *m_pUnknown118;
        unsigned char m_unmodelled11C[0x140 - 0x11C];

        CD2_LAYOUT_CHECKS(cAmbientTrafficBehaviour,
            CD2_SIZE(cAmbientTrafficBehaviour, 0x140)
            CD2_OFFSET(cAmbientTrafficBehaviour, m_bIsNight, 0xC4)
            CD2_OFFSET(cAmbientTrafficBehaviour, m_pUnknownE4, 0xE4)
            CD2_OFFSET(cAmbientTrafficBehaviour, m_pUnknown118, 0x118))
    };
}

#endif

