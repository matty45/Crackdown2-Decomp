// Prop::cPrismaticProp (Crackdown 2): STAND-IN for the class name only. Base Prop::cPivotBasedProp, as in RuffKing's
// header; RetClassName (0x8273B5A0) is slot 11 of the vtable at 0x821405E8, as cNonGameBase's RetClassName.
#ifndef PROP_CPRISMATICPROP_H
#define PROP_CPRISMATICPROP_H

#include "Prop/cPivotBasedProp.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/vec3.h"

class hkPrismaticConstraintData;
class hkConstraintInstance;

namespace Prop
{
    class cPrismaticProp : public Prop::cPivotBasedProp
    {
    public:
        // CD2 script registration names these nonvirtual no-argument actions;
        // the reference header supplies their void signatures.
        void SlideToMax();
        void SlideToMin();
        void SlideFree();
        // CD2 placement factory 0x8273B5B0; constructor signature follows RuffKing.
        cPrismaticProp(GOM::cObjectPrototype *);
        // CD2 0x8273BC98: restores this class's vtables (primary 0x821405E8), then calls the base destructor.
        // Out of line: cLift's and cWeaponCabinetDoor's destructors call it.
        virtual ~cPrismaticProp();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing layout; CD2 factory 0x8273B548 allocates 0x530 and calls constructor 0x8273CBD0.
        class cPrismaticPropPrototype : public cPivotBasedProp::cPivotBasedPropPrototype
        {
        public:
            cPrismaticPropPrototype(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            float m_fMinLinearLimit;
            float m_fMaxLinearLimit;
            float m_fSlideSpeed;
            float m_fSlideGain;

            CD2_LAYOUT_CHECKS(cPrismaticPropPrototype,
                CD2_SIZE(cPrismaticPropPrototype, 0x530)
                CD2_OFFSET(cPrismaticPropPrototype, m_fMinLinearLimit, 0x520)
                CD2_OFFSET(cPrismaticPropPrototype, m_fMaxLinearLimit, 0x524)
                CD2_OFFSET(cPrismaticPropPrototype, m_fSlideSpeed, 0x528)
                CD2_OFFSET(cPrismaticPropPrototype, m_fSlideGain, 0x52C))
        };
        static const Fun_Runtime::cClass *ms_pcPrismaticPropClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x8273B4D8 / 0x8273B4E8: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;

        // CD2 primary table 0x821405E8 has 376 slots: RuffKing's new virtuals in declaration order from slot 345
        // (non-const RetSTATE_* first: MSVC reverses overload slots, see cHingedProp.h).
    protected:
        virtual void CreateMotor(float fVelocity, float fGain);   // slot 345
        virtual void DestroyMotor();                              // slot 346
        virtual void CreateConstraint();                          // slot 347
        virtual void DestroyConstraint();                         // slot 348
        // Reference names; CD2's min/max state callbacks tail-call 0x8273CA70/0x8273CB20.
        void ForceToMin();
        void ForceToMax();
        virtual void OnFinishedSlidingToMin();                    // slot 349
        // RuffKing fields; CD2's constructor (0x8273BA68) initializes them at these offsets.
        Fun_Runtime::Mtx m_InitialTransform;
        Fun_Runtime::Vec3 m_vecOriginalWorldPos;
        Fun_Runtime::Vec3 m_PivotInWorldSpace;
        Fun_Runtime::Vec3 m_vecWorldSlideAxis;
        Fun_Runtime::Vec3 m_vecWorldPerpAxis;
        float m_fSlideSpeed;
        hkPrismaticConstraintData *m_pConstraintData;
        hkConstraintInstance *m_pConstraint;
        virtual bool IsKeyframed();                               // slot 350
        class STATE_Min : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            // Inline: cSlidingDoor's override expands it (0x82746D90: the cast selected branch-free, which only an
            // inline call's argument gives). The out-of-line copy is 0x8273CE20.
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM)
            {
                static_cast<cPrismaticProp *>(pSM)->ForceToMin();
            }
        };
        static Fun_Runtime::State *StaticRetSTATE_Min();
        virtual Fun_Runtime::State *RetSTATE_Min();   // slots 351/352
        virtual Fun_Runtime::State *RetSTATE_Min() const;
        class STATE_Max : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            // Inline, as STATE_Min's (cSlidingDoor 0x82746E20; out-of-line copy 0x8273CE38).
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM)
            {
                static_cast<cPrismaticProp *>(pSM)->ForceToMax();
            }
        };
        static Fun_Runtime::State *StaticRetSTATE_Max();
        virtual Fun_Runtime::State *RetSTATE_Max();   // slots 353/354
        virtual Fun_Runtime::State *RetSTATE_Max() const;
        class STATE_Sliding_To_Min : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void LeavePhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void Process(Fun_Runtime::cStateMachine *pSM);
        };
        static Fun_Runtime::State *StaticRetSTATE_Sliding_To_Min();
        virtual Fun_Runtime::State *RetSTATE_Sliding_To_Min();   // slots 355/356
        virtual Fun_Runtime::State *RetSTATE_Sliding_To_Min() const;
        class STATE_Sliding_To_Max : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void LeavePhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void Process(Fun_Runtime::cStateMachine *pSM);
        };
        static Fun_Runtime::State *StaticRetSTATE_Sliding_To_Max();
        virtual Fun_Runtime::State *RetSTATE_Sliding_To_Max();   // slots 357/358
        virtual Fun_Runtime::State *RetSTATE_Sliding_To_Max() const;
        class STATE_Sliding_Free : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
            virtual void EnterPhysicalState(Fun_Runtime::cStateMachine *pSM);
            virtual void LeavePhysicalState(Fun_Runtime::cStateMachine *pSM);
        };
        static Fun_Runtime::State *StaticRetSTATE_Sliding_Free();
        virtual Fun_Runtime::State *RetSTATE_Sliding_Free();   // slots 359/360
        virtual Fun_Runtime::State *RetSTATE_Sliding_Free() const;
        class STATE_Broken_Off : public Prop::cPivotBasedProp::STATE_Base
        {
        public:
            virtual void BeginState(Fun_Runtime::cStateMachine *pSM);
        };
        static Fun_Runtime::State *StaticRetSTATE_Broken_Off();
        virtual Fun_Runtime::State *RetSTATE_Broken_Off();   // slots 361/362
        virtual Fun_Runtime::State *RetSTATE_Broken_Off() const;
        virtual void GoToInitialState();                          // slot 363
        // Slots 364..369.
        virtual void GoToMinState() { GoTo_State(RetSTATE_Min()); }
        virtual void GoToMaxState() { GoTo_State(RetSTATE_Max()); }
        virtual void GoToSlidingToMinState() { GoTo_State(RetSTATE_Sliding_To_Min()); }
        virtual void GoToSlidingToMaxState() { GoTo_State(RetSTATE_Sliding_To_Max()); }
        virtual void GoToSlidingFreeState() { GoTo_State(RetSTATE_Sliding_Free()); }
        virtual void GoToBrokenOffState() { GoTo_State(RetSTATE_Broken_Off()); }

    public:
        // Slots 370..375.
        virtual bool IsInMinState() { return IsIn_State(RetSTATE_Min()); }
        virtual bool IsInMaxState() { return IsIn_State(RetSTATE_Max()); }
        virtual bool IsInSlidingToMinState() { return IsIn_State(RetSTATE_Sliding_To_Min()); }
        virtual bool IsInSlidingToMaxState() { return IsIn_State(RetSTATE_Sliding_To_Max()); }
        virtual bool IsInSlidingFreeState() { return IsIn_State(RetSTATE_Sliding_Free()); }
        virtual bool IsInBrokenOffState() { return IsIn_State(RetSTATE_Broken_Off()); }

        // CD2: cPrismaticProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x8273EE70
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x8273BD80
        virtual bool IsSelfActivated(); // 167: 0x8235AC80
        virtual void EnterGhostState(); // 271: 0x8273BF28
        virtual bool CanBeCarriedBy(CHARACTER::cCharacter *pCharacter); // 283: 0x8273BE58
        virtual void Breakoff(bool bForce); // 314: 0x8273BF00
        virtual void OnSpawnedAsFragment(cGameBase *pParent); // 317: 0x8273BF68
        virtual void vf320(); // 320: 0x827E56A8
        virtual void CreateConstraintData(); // 341: 0x8273C0F8
        virtual void DestroyConstraintData(); // 342: 0x8273C570
        virtual Fun_Runtime::cScriptTypeRegistration const * RetScriptTypeRegistration() const; // cSafeDeletable 1: 0x827361D0
    public:
        CD2_LAYOUT_CHECKS(cPrismaticProp,
            CD2_SIZE(cPrismaticProp, 0xED0)
            CD2_OFFSET(cPrismaticProp, m_InitialTransform, 0xE40)
            CD2_OFFSET(cPrismaticProp, m_vecOriginalWorldPos, 0xE80)
            CD2_OFFSET(cPrismaticProp, m_vecWorldPerpAxis, 0xEB0)
            CD2_OFFSET(cPrismaticProp, m_fSlideSpeed, 0xEC0)
            CD2_OFFSET(cPrismaticProp, m_pConstraint, 0xEC8))

    public:
        // CD2 table 0x821405E8 differs from cPivotBasedProp at these inherited slots.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // slot 18: 0x8273BD50
    };
}

#endif // PROP_CPRISMATICPROP_H
