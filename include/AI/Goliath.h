#include "gom/object_prototype.h"
#include "rws/attributes.h"
// AI::Goliath (Crackdown 2): STAND-IN for the class name only. Base AI::NPCBehaviourSM, as in RuffKing's header;
// RetClassName (0x824B0F18) is slot 11 of the vtable at 0x821096A0, as cNonGameBase's RetClassName.
#ifndef AI_GOLIATH_H
#define AI_GOLIATH_H

#include "AI/NPCBehaviourSM.h"
#include "AI/NPCBehaviourPrototype.h"
#include "fun_runtime/vec3.h"
#include "cd2/layout.h"

namespace AI
{
    class cAIEventSubscription;

    // RuffKing: AI::GoliathPrototype : NPCBehaviourPrototype, 144 bytes. CD2's Goliath::MakeNew (0x824B0EA8) allocates
    // 0x90, calls NPCBehaviourPrototype's constructor (0x824A8608) and stores this class's vptrs; its table
    // (0x82109670) overrides slot 1 with 0x824B2560.
    class GoliathPrototype : public NPCBehaviourPrototype
    {
    public:
        __forceinline GoliathPrototype(const RWS::CAttributePacket &packet) : NPCBehaviourPrototype(packet) {}
        virtual void HandleAttributes(const RWS::CAttributePacket &);

        CD2_LAYOUT_CHECKS(GoliathPrototype,
            CD2_SIZE(GoliathPrototype, 0x90))
    };

    class Goliath : public AI::NPCBehaviourSM
    {
    public:
        virtual void Slot2(); // cSafeDeletable slot 2: CD2 0x824B1D60

        // CD2 spawning initializer 0x82F93B58 names placement factory 0x824b0f28.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static const Fun_Runtime::cClass *ms_pGoliathClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;

        // __forceinline: CD2 inlines this constructor into SpawnFromPrototype (0x824B0F28), which calls
        // NPCBehaviourSM's constructor (0x824ABA30) out of line and then initialises the fields below (names ours).
        __forceinline Goliath()
            : m_nUnknownE0(0), m_nUnknownE4(0xFFFF), m_nUnknownE8(0), m_pOnTookDamageSub(0), m_pOnDiedSub(0), m_fUnknownF4(0.0f) {}

    private:
        Fun_Runtime::Vec3 m_vVelocityOverride; // 0xD0 (RuffKing's name: Set/GetControlsVelocityOverride store and return it)
        unsigned int m_nUnknownE0;      // 0xE0
        unsigned short m_nUnknownE4;    // 0xE4 (read with lhz and compared with 0xFFFF)
        unsigned int m_nUnknownE8;      // 0xE8
        cAIEventSubscription *m_pOnTookDamageSub; // 0xEC (Burn's field order; OnExit unsubscribes it)
        cAIEventSubscription *m_pOnDiedSub;       // 0xF0
        float m_fUnknownF4;             // 0xF4
        unsigned char m_unmodelledF8[0x100 - 0xF8];

        // 0x100: the size Goliath's class registrar gives.
        CD2_LAYOUT_CHECKS(Goliath,
            CD2_SIZE(Goliath, 0x100)
            CD2_OFFSET(Goliath, m_vVelocityOverride, 0xD0)
            CD2_OFFSET(Goliath, m_nUnknownE4, 0xE4)
            CD2_OFFSET(Goliath, m_fUnknownF4, 0xF4))

    public:
        // CD2 table 0x821096A0 differs from NPCBehaviourSM at these inherited slots.
        virtual void OnEnter(); // slot 68: 0x824B10E8
        virtual void OnExit(); // slot 69: 0x824B12F8
        virtual void Update(float fDeltaTime); // slot 71: 0x824B1790
        virtual void OnEnterReplicatedState(unsigned char); // slot 72: 0x824B1190
        virtual void OnCharacterEvent(unsigned char nEventType, unsigned char nEventSubType, unsigned char nEvent); // slot 80: 0x824B1E00
        virtual unsigned char GetStateReplicationInfo() const; // slot 89: 0x824B12C0
        virtual bool HasControlsVelocityOverride() const; // slot 90: 0x824B0FF0
        virtual const Fun_Runtime::Vec3 &GetControlsVelocityOverride() const; // slot 91: 0x82564710
        virtual void SetControlsVelocityOverride(const Fun_Runtime::Vec3 &); // slot 92: 0x824B1030
        virtual unsigned int RetCorpseFadeOutTimeMillis() const; // slot 93: 0x824B12F0
        virtual IBehaviourState *GetState(unsigned char nState); // slot 100: 0x824B1348
    };
}

#endif // AI_GOLIATH_H
