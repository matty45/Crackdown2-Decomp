#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cAgencyATV (Crackdown 2): STAND-IN. Base Vehicle::cAgencyCar: CD2's inheritance registrar (0x82FEAC70) names
// it and the constructor (0x826E33A0) calls cAgencyCar's (0x826EC3C0) first. StaticCreateClass (0x826E3300) builds
// cClass(0x12065, "cAgencyATV", 0x31F0); 0x31F0 is the size its registrar gives. Neither reference build has the class;
// its own fields are not modelled.
#ifndef UNKNOWN_CAGENCYATV_H
#define UNKNOWN_CAGENCYATV_H

#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "Vehicle/cAgencyCar.h"
#include "Vehicle/cFixedVehicleTurret.h"
#include "VFX/cParticleEffectInstance.h"

namespace unknown
{
    class cAgencyATV : public Vehicle::cAgencyCar
    {
    public:
        // CD2 0x826E33A0; the placement factory (0x826E23D8) forwards only this.
        cAgencyATV();
        // CD2 0x826E2300: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x826E23C8: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826E5440: primary virtual slot 418; cVehicle's IsUpRight and IsDoorAngleOk gate it.
        virtual bool IsOkToInteract();
        // CD2 0x826E54A8 / 0x826E5508 / 0x826E5568: the cCar RetVal wrappers, slots 18 / 38 / 37.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *pPrototype);
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &mTransform);
        virtual Fun_Runtime::RetVal Slot37();
        virtual ~cAgencyATV();
        // The other primary slots where CD2's table (0x821361E8) holds an address cAgencyCar's (0x8201C090) does not;
        // names and signatures are the bases'. Slot 14's body is shared with cAgencyTank's by identical-code folding.
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype);                                  // 13: 0x826E4F30
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype);                                  // 14: 0x826FD360
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x826E5B18
        virtual void PostTickUpdate(float fDeltaTime);                                  // 24: 0x826E7A28
        virtual Fun_Runtime::RetVal TermForReuse();             // 39: 0x826E5218
        virtual float TakeDamage(Damage::cDamage &Damage);      // 76: 0x826E8DB8
        virtual void vf395();                                   // 395: 0x827E56A8
        virtual void vf435();                                   // 435: 0x826E7F60
        virtual void vf488();                                   // 488: 0x826E36B0
        // This class's own virtuals, slots 495 and 496 (CD2's table has 497 slots, cAgencyCar's 495).
        virtual void vf495();                                   // 495: 0x826E7838
        virtual void vf496();                                   // 496: 0x826E9248
        // cReplicatedClass overrides (CD2's secondary table 0x82136A48).
        virtual void ReplicateInitialFields();                  // 8: 0x826E8C68
        virtual void ReplicateFields();                         // 9: 0x826E91B8
        virtual unsigned int GetMaxReplicatedFields() const;    // 23: 0x82889810
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcAgencyATVClass;
        static Fun_Runtime::cClass &StaticCreateClass();

    private:
        // CD2 0x826E8CC0, called by the three RetVal wrappers above. Its body is cAgencyTank::SetupTurret's (RuffKing's
        // name) plus the yaw interpolation rate.
        void SetupTurret();
        // CD2 0x826E8950 (five callers): store the replicated 3-bit field and post its one-shot events. Name ours.
        void SetReplicatedBits(unsigned char nBits);

        unsigned char m_unmodelled30B0[0x30B8 - 0x30B0];
        // Names ours: ReplicateInitialFields/ReplicateFields (0x826E8C68/0x826E91B8) write these two network
        // fields (IDs 0x17 as three bits, 0x18 as a byte); nothing else in this class reads them.
        unsigned char m_ucReplicatedBits;                       // 0x30B8
        unsigned char m_unmodelled30B9[0x3100 - 0x30B9];
        // The name is ours: the Init/Reinitialise/Slot37 wrappers clear it after SetupTurret.
        unsigned int m_nResetStateField;                        // 0x3100
        unsigned char m_ucReplicatedValue;                      // 0x3104
        // The destructor (0x826E3530) stops, orphans, terminates and releases these eleven effect instances. Name ours.
        VFX::cParticleEffectInstance *m_apEffectInstance[11];   // 0x3108
        unsigned char m_unmodelled3134[0x3140 - 0x3134];
        // CD2 embeds a cFixedVehicleTurret here: its ReplicateInitialFields/ReplicateFields (0x826B7E18/0x826B7E88)
        // and the tunings SetupTurret (0x826E8CC0) writes (offsets 0x18..0x38, 0x60, 0x70, 0x7C, 0x80) all fall in
        // this range. Fields are the shared header's; the class itself is 0x90 bytes.
        Vehicle::cFixedVehicleTurret m_Turret;                   // 0x3140
        unsigned char m_unmodelled31D0[0x31F0 - 0x31D0];

        CD2_LAYOUT_CHECKS(cAgencyATV,
            CD2_SIZE(cAgencyATV, 0x31F0)
            CD2_OFFSET(cAgencyATV, m_ucReplicatedBits, 0x30B8)
            CD2_OFFSET(cAgencyATV, m_nResetStateField, 0x3100)
            CD2_OFFSET(cAgencyATV, m_ucReplicatedValue, 0x3104)
            CD2_OFFSET(cAgencyATV, m_apEffectInstance, 0x3108)
            CD2_OFFSET(cAgencyATV, m_Turret, 0x3140))
    };
}

#endif // UNKNOWN_CAGENCYATV_H
