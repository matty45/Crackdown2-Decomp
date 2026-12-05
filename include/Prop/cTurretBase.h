// Prop::cTurretBase (Crackdown 2): STAND-IN for the class name only. Base Prop::cProp, as in RuffKing's header;
// RetClassName (0x82747FD8) is slot 11 of the vtable at 0x82144C88, as cNonGameBase's RetClassName.
#ifndef PROP_CTURRETBASE_H
#define PROP_CTURRETBASE_H

#include "Prop/cProp.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/retval.h"

namespace Equip { class cWeapon; }
namespace Vehicle { class cVehicle; }
namespace CHARACTER { class cCharacter; }

// Descriptive name: CD2 0x82887D38 removes the object's entry from both per-type registries,
// destroys its registration record, and returns whether an entry was found. Most types match by the object pointer;
// type 12 compares a pointed-to object ID instead, so the chopper's TermForReuse passes a local ID (0x826F28F0).
bool RemoveObjectTypeRegistration(int type, void *object);

namespace Prop
{
    class cTurretBase : public Prop::cProp
    {
    public:
        virtual ~cTurretBase();
        // CD2 placement factory 0x82747FE8 tail-calls constructor 0x82748248.
        cTurretBase(GOM::cObjectPrototype *);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing names; CD2 MakeNew (0x82747F68) allocates 0x500 bytes and only
        // invokes cPropPrototype's constructor before installing the derived vtables.
        class cTurretBasePrototype : public cProp::cPropPrototype
        {
        public:
            cTurretBasePrototype(const RWS::CAttributePacket &packet) : cPropPrototype(packet) {}
            // CD2 prototype vtable slot 5, 0x827480A0.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            float m_fTurretRotAccel;
            float m_fGunRotAccel;
            float m_fTurretRotSpeed;
            float m_fGunRotSpeed;

            CD2_LAYOUT_CHECKS(cTurretBasePrototype,
                CD2_SIZE(cTurretBasePrototype, 0x500)
                CD2_OFFSET(cTurretBasePrototype, m_fTurretRotAccel, 0x4F0)
                CD2_OFFSET(cTurretBasePrototype, m_fGunRotAccel, 0x4F4)
                CD2_OFFSET(cTurretBasePrototype, m_fTurretRotSpeed, 0x4F8)
                CD2_OFFSET(cTurretBasePrototype, m_fGunRotSpeed, 0x4FC))
        };
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static const Fun_Runtime::cClass *ms_pcTurretBaseClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual const char *RetClassName() const;

    private:
        // RuffKing names; CD2 0x827485B0 destroys these safe pointers at 0xE40 then 0xE30.
        Fun_Runtime::cSafeDeletablePointer<Equip::cWeapon> m_pWeapon;
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacter> m_pUsingCharacter;
        // RuffKing's name and type (its +0xEC0, 0x70 below as m_pWeapon is): RetCollisionSystemGroup (0x82748990)
        // forwards to it.
        Vehicle::cVehicle *m_pVehicle;                                          // 0xE50
        unsigned char m_nVehicleSlot;                                           // 0xE54
        unsigned char m_unknownE55[0x1040 - 0xE55];
        // Angle/id state. The offsets are CD2's (SetTurretRotation 0x82748BE0 writes the first three groups, and
        // ReplicateInitialFields 0x8274B0F0 stores the ids here); the names follow Burn's cTurretBase fields.
        float m_fPrevBaseAngle;                                                 // 0x1040
        float m_fPrevHandleAngle;                                               // 0x1044
        float m_fBaseAngle;                                                     // 0x1048
        float m_fHandleAngle;                                                   // 0x104C
        float m_fDesiredBaseAngle;                                              // 0x1050
        float m_fDesiredHandleAngle;                                            // 0x1054
        unsigned int m_nUsingCharacterID;                                       // 0x1058
        unsigned int m_nVehicleID;                                              // 0x105C
        float m_fTurretMaxAngleLeft;                                            // 0x1060
        float m_fTurretMaxAngleRight;                                           // 0x1064
        float m_fTurretSpinAngleLeft;                                           // 0x1068
        float m_fTurretSpinAngleRight;                                          // 0x106C
        unsigned char m_unknown1070[0x1073 - 0x1070];
        // RuffKing's name (its +0x10E3): Term (0x827488D0) sets it around SetMountedWeapon.
        bool m_bIsProcessingTerm;                                               // 0x1073
        unsigned char m_unknown1074[0x1080 - 0x1074];

    public:
        // RuffKing's/Burn's name; CD2's ApplyForce overrides test it through this inline accessor (cmpwi).
        Vehicle::cVehicle *RetVehicle() const { return m_pVehicle; }

        // CD2: cTurretBase's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x827488D0
        // RuffKing's names. CD2 passes SetCharacterInteracting (0x8274AB40, 11 callers) the character only; its body
        // keeps no second argument. SetMountedWeapon is CD2 0x82748CC0.
        void SetCharacterInteracting(CHARACTER::cCharacter *pChar);
        void SetMountedWeapon(Equip::cWeapon *pWeapon, bool bForceDelete);
        virtual bool EnterPhysicalState(); // 7: 0x82748A08
        virtual void Slot14(); // 14: 0x827489C0
        virtual void TickUpdate(float fDeltaTime); // 23: 0x8274B008
        virtual bool EnterRenderableState(eResourcesType); // 31: 0x82748B10
        virtual void Slot61(); // 60: 0x8274BA40
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x82748BB8
        // RuffKing's overload (out of line there, 0x82867200, which the override above calls with bForceDamage false); CD2
        // has no copy: its override (0x82748BB8) expands it.
        float TakeDamage(Damage::cDamage &Damage, bool bForceDamage)
        {
            if (m_nMotionType == eMT_DYNAMIC || bForceDamage || m_bRequestingDeath)
                return cProp::TakeDamage(Damage);
            return 0.0f;
        }
        virtual unsigned char RetCollisionLayer(); // 196: 0x82748940
        virtual unsigned short RetCollisionSystemGroup(); // 197: 0x82748990
        virtual void vf226(); // 226: 0x8274BB58
        // RuffKing/Burn names: the two ApplyForce overloads (reference build's `ApplyForce(float, Vec3 const &)` and
        // `ApplyForce(float, Vec3 const &, Vec3 const &)`).
        virtual void vf235(float, Fun_Runtime::Vec3 const &); // 235: 0x8274BC28
        virtual void vf236(float, Fun_Runtime::Vec3 const &, Fun_Runtime::Vec3 const &); // 236: 0x8274BBC8
        virtual void CalculateLOD(int); // cReplicatedClass 3: 0x8274BAF0
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x8274B0F0
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x8274B2B0
        virtual void SetPingedFieldStatesForNode(unsigned char); // cReplicatedClass 20: 0x8274B268
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x8288EA78
    private:
        // CD2: cTurretBase's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void vf272(); // 272: 0x82686318
    private:
        CD2_LAYOUT_CHECKS(cTurretBase,
            CD2_SIZE(cTurretBase, 0x1080)
            CD2_OFFSET(cTurretBase, m_pWeapon, 0xE30)
            CD2_OFFSET(cTurretBase, m_pUsingCharacter, 0xE40)
            CD2_OFFSET(cTurretBase, m_pVehicle, 0xE50)
            CD2_OFFSET(cTurretBase, m_nVehicleSlot, 0xE54)
            CD2_OFFSET(cTurretBase, m_fPrevBaseAngle, 0x1040)
            CD2_OFFSET(cTurretBase, m_fPrevHandleAngle, 0x1044)
            CD2_OFFSET(cTurretBase, m_fBaseAngle, 0x1048)
            CD2_OFFSET(cTurretBase, m_fHandleAngle, 0x104C)
            CD2_OFFSET(cTurretBase, m_fDesiredBaseAngle, 0x1050)
            CD2_OFFSET(cTurretBase, m_fDesiredHandleAngle, 0x1054)
            CD2_OFFSET(cTurretBase, m_nUsingCharacterID, 0x1058)
            CD2_OFFSET(cTurretBase, m_nVehicleID, 0x105C)
            CD2_OFFSET(cTurretBase, m_fTurretMaxAngleLeft, 0x1060)
            CD2_OFFSET(cTurretBase, m_fTurretMaxAngleRight, 0x1064)
            CD2_OFFSET(cTurretBase, m_fTurretSpinAngleLeft, 0x1068)
            CD2_OFFSET(cTurretBase, m_fTurretSpinAngleRight, 0x106C)
            CD2_OFFSET(cTurretBase, m_bIsProcessingTerm, 0x1073))

    public:
        // CD2 table 0x82144C88 differs from cProp at these inherited slots.
        virtual Fun_Runtime::RetVal Init(const GOM::cSpawner *); // slot 18: 0x827486E8
    };
}

#endif // PROP_CTURRETBASE_H
