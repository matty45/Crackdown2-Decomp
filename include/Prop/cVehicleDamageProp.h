#include "fun_runtime/class.h"
#include "rws/attributes.h"
// Prop::cVehicleDamageProp (Crackdown 2): STAND-IN for the class name only. Base Prop::cProp, as in RuffKing's header;
// RetClassName (0x82731E10) is slot 11 of the vtable at 0x82011120, as cNonGameBase's RetClassName.
#ifndef PROP_CVEHICLEDAMAGEPROP_H
#define PROP_CVEHICLEDAMAGEPROP_H

#include "Prop/cProp.h"
#include "fun_runtime/safedeletablepointer.h"

namespace Vehicle { class cVehicle; }

namespace Prop
{
    class cVehicleDamageProp : public Prop::cProp
    {
    public:
        // CD2 table 0x82011120 extends the inherited interface at these slots.
        // RuffKing's RetVehicle; CD2 0x827321E8 (slot 341) downcasts the safe pointer's payload.
        virtual Vehicle::cVehicle *RetVehicle();
        virtual void vf342();

        static const Fun_Runtime::cClass *ms_pcVehicleDamagePropClass;
        // RuffKing's instance counter; CD2's constructor (0x82731E40) increments 0x83800FA0 and the
        // out-of-line destructor (0x8234EC90) decrements it.
        static unsigned int ms_nNumInstances;
        // CD2 0x8234EC90: restores this class's vtables (primary 0x82011120), then calls cProp's destructor.
        virtual ~cVehicleDamageProp();
        // CD2 0x8232A5E8 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 placement factory 0x82731E20 tail-calls constructor 0x82731E40.
        cVehicleDamageProp(GOM::cObjectPrototype *);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing name and base; CD2 MakeNew (0x82731DA0) allocates 0x4F0 and adds no fields.
        class cVehicleDamagePropPrototype : public cProp::cPropPrototype
        {
        public:
            cVehicleDamagePropPrototype(const RWS::CAttributePacket &packet) : cPropPrototype(packet) {}
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            virtual void HandleAttributes(const RWS::CAttributePacket &);

            CD2_LAYOUT_CHECKS(cVehicleDamagePropPrototype,
                CD2_SIZE(cVehicleDamagePropPrototype, 0x4F0))
        };
        virtual const char *RetClassName() const;
        // CD2: cVehicleDamageProp's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x82732110
        virtual bool EnterPhysicalState(); // 7: 0x8224BF78
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x82732350
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x82732028
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x82730F50
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82732358
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x82732458
        virtual void Slot64(); // 63: 0x82732148
        virtual void vf68(); // 68: 0x82732030
        virtual void ApplyBlastDamageEffect(Damage::cDamage &, bool); // 92: 0x82732A00
        virtual PHYSICS::cColData *RetCollisionData(); // 147: 0x82730BC0
        virtual void SetPtrCollisionData(PHYSICS::cColData *pData); // 148: 0x82730BB8
        virtual hkCollidableQualityType RetCollidableQuality(hkMotion::MotionType); // 156: 0x8288F788
        virtual void EnterGhostState(); // 271: 0x82732200
        virtual void LeaveGhostState(); // 272: 0x827322C0
        virtual bool ShouldHaveObjectPathPhantom(); // 288: 0x82732A18
        virtual void OnSpawnedAsFragment(cGameBase *pParent); // 317: 0x82731120
        virtual void vf327(); // 327: 0x82730BA0
        virtual void vf328(); // 328: 0x82730BA8
        virtual void vf329(); // 329: 0x82732460
        virtual void vf333(); // 333: 0x82732A90
        virtual void vf334(); // 334: 0x823872E0
        virtual Fun_Runtime::cClass const & RetClass() const; // cBody 0: 0x82731D18
        virtual bool IsA(Fun_Runtime::cClass const &) const; // cBody 1: 0x82731D20

    public:
        // CD2 table 0x82011120 differs from cProp at these inherited slots.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // slot 18: 0x827320B8

    protected:
        // RuffKing's type; CD2's destructor (0x8234EC90) restores 0x82155680 here and unlinks the node.
        Fun_Runtime::cSafeDeletablePointer<Vehicle::cVehicle> m_pVehicle;
        // RuffKing's m_pVehiclePrototype, shifted with CD2's base; HandleRenderableResources (0x82732020)
        // passes it to cGameBase's slot-15 body (0x82323C98).
        GOM::cObjectPrototype *m_pVehiclePrototype;              // 0xE40
    private:
        unsigned char m_unknownE44[0xEB4 - 0xE44];
        // RuffKing's name, 0x70 below its offset as m_pVehicle; Init (0x827320B8) sets it to -1.
        unsigned int m_nLastValidOwnerID;                       // 0xEB4
        unsigned char m_unknownEB8[0xEC0 - 0xEB8];
        // Descriptive name is ours: the constructor (0x82731E40) and Term (0x82732110) clear this word.
        int m_nFieldEC0;
        unsigned char m_unknownEC4[0xED0 - 0xEC4];

        CD2_LAYOUT_CHECKS(cVehicleDamageProp,
            CD2_SIZE(cVehicleDamageProp, 0xED0)
            CD2_OFFSET(cVehicleDamageProp, m_pVehicle, 0xE30)
            CD2_OFFSET(cVehicleDamageProp, m_pVehiclePrototype, 0xE40)
            CD2_OFFSET(cVehicleDamageProp, m_nLastValidOwnerID, 0xEB4)
            CD2_OFFSET(cVehicleDamageProp, m_nFieldEC0, 0xEC0))
    };
}

#endif // PROP_CVEHICLEDAMAGEPROP_H
