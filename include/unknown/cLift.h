#include "Prop/cPrismaticProp.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cLift (Crackdown 2): STAND-IN; derived storage is not modelled yet.
// StaticCreateClass (0x82738F88) builds cClass(0x102B, "cLift", 0xF30); 0xF30 is the size its registrar gives.
// Base cPrismaticProp: CD2's inheritance registrar 0x82FF7770 names it, and the destructor 0x82739178 calls
// cPrismaticProp's (0x8273BC98).
#ifndef UNKNOWN_CLIFT_H
#define UNKNOWN_CLIFT_H

#include "fun_runtime/class.h"

namespace unknown
{
    class cLift : public Prop::cPrismaticProp
    {
    public:
        // Prototype name ours, from cLift::MakeNew (0x82738E98).
        // CD2 confirms the shared parent constructor and Init slot 5 (0x8273A680).
        // Interface only: this does not describe instance fields or allocation size.
        class cLiftPrototype : public Prop::cPrismaticProp::cPrismaticPropPrototype
        {
        public:
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
        };

        // CD2 0x82739020, called by the placement factory 0x82738F28.
        cLift(GOM::cObjectPrototype *);
        // CD2 0x82739178.
        virtual ~cLift();
        // CD2 0x82738E28: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x82738E38: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        // CD2 0x82738F18: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 spawning initializer 0x82FF7828 names placement factory 0x82738f28.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcLiftClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2: cLift's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool EnterPhysicalState(); // 7: 0x82739A00
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x8273A4C8
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82739B80
        virtual void LeavePhysicalState(); // 27: 0x82739638
        virtual bool EnterRenderableState(eResourcesType); // 31: 0x82739630
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x82457958
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x82739900
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint); // 158: 0x827397F8
    protected:
        virtual bool IsKeyframed(); // 350: 0x8288FB78
    };
}

#endif // UNKNOWN_CLIFT_H
