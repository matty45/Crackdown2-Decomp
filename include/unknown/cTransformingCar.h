// unknown::cTransformingCar (Crackdown 2): STAND-IN. StaticCreateClass (0x826AB6D8) builds
// cClass(0x14, "cTransformingCar", 0x67D0); 0x67D0 is the size its registrar gives. Its inheritance registrars
// (0x82FE7100, 0x82FE7168) name cCar and cTransforming as its parents. Its constructor (0x822D32D0) builds
// cTransforming at 0 (table 0x82133AE0) and cCar at 0x3640 (table 0x8201B8D0), so its own fields start at 0x66B0
// (0x826ABBD0 reads +0x66B4); they are not modelled.
#ifndef UNKNOWN_CTRANSFORMINGCAR_H
#define UNKNOWN_CTRANSFORMINGCAR_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "rws/eventid.h"
#include "unknown/cTransforming.h"
#include "Vehicle/cCar.h"

class hkEntity;

namespace unknown
{
    class cTransformingCar : public cTransforming, public Vehicle::cCar
    {
    public:
        // CD2 0x822D32D0; the placement factory (0x826AB528) forwards only this.
        cTransformingCar();
        // CD2 0x826AB518: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826AB450 / 0x826AB460: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x826ABBD0: cTransforming slot 3; calls cCar's Term and unlinks its event id.
        virtual Fun_Runtime::RetVal Term();
        // Overrides cTransforming slot 4 (0x826ABB80) and, through cCar's thunk (0x826B1AC8), cVehicle slot 27.
        virtual void LeavePhysicalState();
        // CD2 0x826B00A0: cCar slot 7; calls cCar's then vf489 (0x826B0720).
        virtual bool EnterPhysicalState();
        // CD2 0x826B0720: cCar slot 489.
        virtual void vf489();
        // CD2 spawning initializer 0x82FE7220 names placement factory 0x826ab528.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTransformingCarClass;
        static Fun_Runtime::cClass &StaticCreateClass();

        // cTransformingCar's own virtuals, after cTransforming's 19 slots.
        virtual void vf19();                    // 19: 0x826B0190
        virtual void vf20();                    // 20: 0x826B01F0

        // The vehicle-side slots (table 0x8201B8D0) whose CD2 address is not cCar's (0x8201A950). Names and signatures are
        // the bases'. Several bodies are shared with cTransformingTruck by identical-code folding
        // (config/symbol_aliases.txt).
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype);                                  // 14: 0x826ABDB0
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x826ABD08
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x826AB9F8
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x826ABED0
        virtual void PostTickUpdate(float fDeltaTime);                                  // 24: 0x826AD340
        virtual Fun_Runtime::RetVal TermForReuse();             // 39: 0x826ABB30
        virtual float TakeDamage(Damage::cDamage &Damage);      // 76: 0x826AF850
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x826AF6D8
        virtual PHYSICS::cColData *RetCollisionData(int nIndex);                                 // 146: 0x826B1CF0
        virtual PHYSICS::cColData *RetCollisionData();                                    // 147: 0x826AB6C0
        virtual void GetLocalAABB(hkAabb *) const;              // 174: 0x826B4768
        virtual void GetWorldAABB(hkAabb *) const;              // 175: 0x826B0CE8
        virtual bool ProcessSpecialCollisionDamage(PHYSICS::cBody *pBodyA, PHYSICS::cBody *pBodyB, hkContactPointAddedEvent &event);                                   // 223: 0x826B1568
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x826AEDB8
        virtual void vf339(unsigned char);                      // 339: 0x826AB6B8
        virtual void vf340();                                   // 340: 0x826B1C40
        virtual bool CreateParts(const char **, unsigned short); // 350: 0x826B2490
        virtual float RetRoofCover();                           // 354: 0x826AD4F0
        virtual void vf356();                                   // 356: 0x8288FB78
        virtual bool IsLightActive(VFX::cGlobalLight *pLight, unsigned char nLightType, unsigned char nIndex); // 382: 0x826AEF00
        virtual bool vf412();                                   // 412: 0x826B19D8
        virtual float RetRampForceMagnitude();                  // 442: 0x826AB590
        virtual float RetRampForceSpeedThreshold();             // 443: 0x826AB5E8
        virtual void ActionUpdate(float);                       // 448: 0x826AD3A8
        virtual void TurnOnVehicleLights();                     // 452: 0x826AF0B8
        virtual void TurnOffVehicleLights(bool bForce);         // 453: 0x826AF368
        virtual void CustomiseShape(hkShape **ppCollisionShape, Vehicle::cLandVehicleData *pVehicleData); // 460: 0x826B0CF0
        virtual void UpdateExhaustVFX(float);                   // 469: 0x826AE0E8
        virtual bool IsExhaustActive(unsigned char);            // 470: 0x826AEF70
        virtual void AddVehicleLights();                        // 472: 0x826AEFB0
        virtual void RemoveVehicleLights();                     // 473: 0x826AF028
        virtual void ResetDamagedLights();                      // 474: 0x826AFA80
        virtual void UpdateLightVFX();                          // 476: 0x826AF600
        virtual void TurnOnAfterlights();                       // 479: 0x826AFC60
        virtual void DamageAfterlights();                       // 480: 0x826AFEA8
        virtual tRenderableInfo vf492();                        // 492: 0x826B0108
        // Slots shared with cTransforming (its 5..14 and 18): CD2's vehicle-side table holds an adjustor thunk to the
        // body in this class's cTransforming table, so these override both bases' virtuals.
        virtual unsigned char vf328();                          // 328: thunk 0x826B1A88 to 0x826AB568
        virtual unsigned char vf329();                          // 329: thunk 0x826B1A48 to 0x826AB570
        virtual unsigned char vf330();                          // 330: thunk 0x826B5C60 to 0x826AB578
        virtual float vf331();                                  // 331: thunk 0x826B5C40 to 0x826AB580
        virtual short vf332();                                  // 332: thunk 0x826B5C38 to 0x826B1C68
        virtual void vf335(int);                                // 335: thunk 0x826B1A90 to 0x826B1C78
        virtual void vf336();                                   // 336: thunk 0x826B5BF0 to 0x8288FB78
        virtual unsigned char vf337();                          // 337: thunk 0x826B5C30 to 0x826AB588
        virtual void vf338();                                   // 338: thunk 0x826B5BE8 to 0x826B1C90
        virtual void vf491();                                   // 491: thunk 0x826B5C18 to 0x826B2AE8
        // cTransforming's slots 15..17.
        virtual void vf15();                                    // 15: 0x826B28B8
        virtual void vf16();                                    // 16: 0x826AD7C8
        virtual void vf17();                                    // 17: 0x826AD640
        virtual void HandleEvents(RWS::CMsg &);                 // CEventHandler 5: 0x826ABC28
        virtual bool CanHaveAttachedSatchelCharge(const Fun_Runtime::Vec3 &) const;// cSatchelChargeTarget 1: 0x826AB640
        // CD2 0x826ABC20: forwards to cCar's slot 13 (0x826B6940).
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype);
        // CD2 0x826AB7C0; its deleting wrapper 0x826AB770 and the adjustor thunks that forward to it (0x826B1A40..)
        // are emitted with this out-of-line destructor.
        virtual ~cTransformingCar();

    private:
        // CD2 offsets only; names are ours. 0x66B0 is the Havok object vf19 releases, 0x66B4 a member the
        // destructor and Term clear.
        hkEntity *m_pField66B0;
        // CD2 0x826ABBD0 unlinks and unregisters this event id; the constructor builds it at 0x826AB398.
        RWS::CEventId m_eventId;
        unsigned char m_unmodelled66BC[0x66E4 - 0x66BC];
        // Names ours; CD2's AddVehicleLights override (0x826AEFB0) passes these arrays to cVehicle::AddVehicleLight
        // with counts 10 and 6 (vehicle-relative 0x30A4/0x30E4 and 0x30CC/0x310C).
        VFX::cGlobalLight *m_apLightSetAVFX[10];                // 0x66E4
        VFX::cGlobalLight *m_apLightSetBVFX[6];                 // 0x670C
        Vehicle::cVehicle::tMarkerInfo m_aLightSetAInfo[10];    // 0x6724
        Vehicle::cVehicle::tMarkerInfo m_aLightSetBInfo[6];     // 0x674C
        unsigned char m_unmodelled6764[0x67C8 - 0x6764];
        // Names ours: two effect instances the transform update (0x826AC4E8) spawns; the destructor releases both.
        VFX::cParticleEffectInstance *m_pTransformEffectA;     // 0x67C8
        VFX::cParticleEffectInstance *m_pTransformEffectB;     // 0x67CC

        CD2_LAYOUT_CHECKS(cTransformingCar,
            CD2_SIZE(cTransformingCar, 0x67D0)
            CD2_OFFSET(cTransformingCar, m_pField66B0, 0x66B0)
            CD2_OFFSET(cTransformingCar, m_eventId, 0x66B4)
            CD2_OFFSET(cTransformingCar, m_pTransformEffectA, 0x67C8))
    };
}

#endif // UNKNOWN_CTRANSFORMINGCAR_H
