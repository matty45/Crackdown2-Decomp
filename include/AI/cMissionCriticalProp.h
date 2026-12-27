// AI::cMissionCriticalProp (Crackdown 2): STAND-IN with cProp base, interactable flag and CD2 size 0xE40.
// Base Prop::cProp and member name follow RuffKing's header;
// RetClassName (0x8245AF38) is slot 11 of the vtable at 0x82102F88, as cNonGameBase's RetClassName.
#ifndef AI_CMISSIONCRITICALPROP_H
#define AI_CMISSIONCRITICALPROP_H

#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "Prop/cProp.h"
#include "AI/cMissionCriticalPropSpawnPoint.h"

namespace AI
{
    class cMissionCriticalProp : public Prop::cProp
    {
    public:
        // Prototype interface from RuffKing; CD2 slot 5 at 0x8245B000. Instance fields are not modelled.
        // CD2's MakeNew (0x8245AEC0) allocates 0x500, calls cPropPrototype's constructor and then stores this class's
        // vptrs and zero at 0x4F0: the constructor is inline. RuffKing: 1280 bytes, m_nInteractionAnimID at 0x4F0.
        class cMissionCriticalPropPrototype : public Prop::cProp::cPropPrototype
        {
        public:
            __forceinline cMissionCriticalPropPrototype(const RWS::CAttributePacket &packet)
                : Prop::cProp::cPropPrototype(packet), m_nInteractionAnimID(0) {}
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            unsigned int m_nInteractionAnimID;

            // CD2: cMissionCriticalPropPrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x8245B010
        public:
            CD2_LAYOUT_CHECKS(cMissionCriticalPropPrototype,
                CD2_SIZE(cMissionCriticalPropPrototype, 0x500)
                CD2_OFFSET(cMissionCriticalPropPrototype, m_nInteractionAnimID, 0x4F0))
        };

        // CD2 spawning initializer 0x82F873A0 names placement factory 0x8245af48.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x8245B0C8: the placement factory (0x8245AF48) calls it out of line with the prototype.
        cMissionCriticalProp(GOM::cObjectPrototype *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcMissionCriticalPropClass;
        // CD2 registered-class table 0x8210350C points at 0x8245AE50/0x8245AE60; bodies are outside this split.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;
        // CD2 0x8245B1E0.
        virtual ~cMissionCriticalProp();
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);
    private:
        // RuffKing name; CD2 constructor 0x8245B0C8 stores one at +0xE30.
        bool m_bInteractable;
        // CD2: cMissionCriticalProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool EnterPhysicalState(); // 7: 0x8272A070
        virtual void SetSpawner(Activity::cSpawnPointBase *pSpawner); // 20: 0x8245B2C8
        virtual void TickUpdate(float fDeltaTime); // 23: 0x822C2DF0
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x8245B338
        virtual void vf78(); // 78: 0x8288FB78
        virtual void vf79(); // 79: 0x8245B428
        virtual void vf83(); // 83: 0x8245B570
        virtual void OnApproachedByLocalPlayer(); // 226: 0x8245B5F8
        virtual unsigned int RetInteractionAnimID() const; // 335: 0x8245B5E8
        // RuffKing's helper name; CD2 0x8245B638 tests its pointer result signed.
        cMissionCriticalPropSpawnPoint *RetMCPSpawner() const
        {
            return static_cast<cMissionCriticalPropSpawnPoint *>(RetSpawner());
        }
        virtual void vf340(); // 340: 0x8245B3A8
    private:
        // CD2: cMissionCriticalProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void LeaveGhostState(); // 272: 0x82686318
    private:
        CD2_LAYOUT_CHECKS(cMissionCriticalProp,
            CD2_SIZE(cMissionCriticalProp, 0xE40)
            CD2_OFFSET(cMissionCriticalProp, m_bInteractable, 0xE30))
    };
}

#endif // AI_CMISSIONCRITICALPROP_H
