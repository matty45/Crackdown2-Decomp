#include "rws/attributes.h"
// Prop::cHingedSpawnDoor (Crackdown 2): STAND-IN for the class name only. Base Prop::cHingedProp, as in RuffKing's
// header; RetClassName (0x82744A78) is slot 11 of the vtable at 0x82012810, as cNonGameBase's RetClassName.
#ifndef PROP_CHINGEDSPAWNDOOR_H
#define PROP_CHINGEDSPAWNDOOR_H

#include "Prop/cHingedProp.h"
#include "AI/cPathObjectOwner.h"

namespace Prop
{
    // RuffKing's bases; CD2's constructor (0x82744CC8) builds cPathObjectOwner inline at 0xEB0.
    class cHingedSpawnDoor : public Prop::cHingedProp, public AI::cPathObjectOwner
    {
    public:
        // CD2 0x82744AA8: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 placement factory 0x82744A88; constructor signature follows RuffKing.
        cHingedSpawnDoor(GOM::cObjectPrototype *);
        // CD2 0x82744DD0: restores this class's vtables, then calls cPathObjectOwner's destructor (0x823B9250).
        virtual ~cHingedSpawnDoor();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's prototype; CD2 MakeNew 0x827449E8 allocates 0x540 and inlines this constructor.
        class cHingedSpawnDoorPrototype : public Prop::cHingedProp::cHingedPropPrototype
        {
        public:
            __forceinline cHingedSpawnDoorPrototype(const RWS::CAttributePacket &packet)
                : cHingedPropPrototype(packet)
            {
                m_vecSpawnDoorDirection.x = 0.0f;
                m_vecSpawnDoorDirection.y = 0.0f;
                m_vecSpawnDoorDirection.z = 1.0f;
            }
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            Fun_Runtime::Vec3 m_vecSpawnDoorDirection;
            CD2_LAYOUT_CHECKS(cHingedSpawnDoorPrototype,
                CD2_SIZE(cHingedSpawnDoorPrototype, 0x540)
                CD2_OFFSET(cHingedSpawnDoorPrototype, m_vecSpawnDoorDirection, 0x530))
        };
        static const Fun_Runtime::cClass *ms_pcHingedSpawnDoorClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x82744E50 (primary slot 61, shared with cHingedDoor where the linker kept this copy).
        virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity);
        // CD2's table (0x82012810) also differs from cHingedProp's (0x8213E830) at slots 23 and 288 (bodies in the
        // link order list's hot region); RuffKing's cHingedSpawnDoor declares TickUpdate.
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x82251A38
        virtual bool ShouldHaveObjectPathPhantom();             // 288: 0x8235AC80
        // cPathObjectOwner overrides, as in RuffKing's cHingedSpawnDoor. CD2's table at 0xEB0 (0x82143FFC) holds the
        // bodies cHingedDoor's (0x82143E2C) holds in slots 0, 1 and 10 (identical code, folded; config/symbol_aliases.txt),
        // and its own OnEnterGraph (0x823B9320; cPathObjectOwner's table holds 0x82580578 there).
        virtual bool CreatePathObject();
        virtual void DestroyPathObject();
        virtual unsigned char GetCost(Kaim::CEntity *, Kaim::CEdge &, Kaim::CConstraint &, float &);
        virtual unsigned char CanGoFromTo(Kaim::CEntity &, const Kaim::CVector &, const Kaim::CVector &);
        virtual void OnEnterGraph(AI::cStreamingGraph *pStreamingGraph);
        virtual void OnExitGraph(AI::cStreamingGraph *pStreamingGraph);
        // CD2 0x82744978 / 0x82744988: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;

    protected:
        // RuffKing's state; CD2's state singleton 0x82744C78 installs table 0x82001288 whose slots 3 and 4 are
        // 0x82744F30/0x82744FB8, the physical-state callbacks.
        class STATE_SpawnDoor : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void LeavePhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void Process(Fun_Runtime::cStateMachine *pSM);
        };
        static Fun_Runtime::State *StaticRetSTATE_SpawnDoor();
        virtual Fun_Runtime::State *RetSTATE_SpawnDoor();       // slots 372/373 (0x82744C78, folded)
        virtual Fun_Runtime::State *RetSTATE_SpawnDoor() const;
        virtual void GoToInitialState();                        // slot 359 (0x82744E20)
        // RuffKing's inline; CD2 slots 374/375 (0x82744AB8/0x82744B00).
        virtual void GoToSpawnDoorState() { GoTo_State(RetSTATE_SpawnDoor()); }
    public:
        virtual bool IsInSpawnDoorState() { return IsIn_State(RetSTATE_SpawnDoor()); }

    protected:
        // RuffKing's name; CD2's constructor (0x82744CC8) stores zero here at 0xED8, just past cPathObjectOwner.
        bool m_bIsDynamicObs;

        CD2_LAYOUT_CHECKS(cHingedSpawnDoor,
            CD2_SIZE(cHingedSpawnDoor, 0xEE0)
            CD2_OFFSET(cHingedSpawnDoor, m_bIsDynamicObs, 0xED8))
    };
}

#endif // PROP_CHINGEDSPAWNDOOR_H
