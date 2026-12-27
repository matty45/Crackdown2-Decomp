// unknown::cTransformingTruck (Crackdown 2): STAND-IN. StaticCreateClass (0x826B1D00) builds cClass(0x15,
// "cTransformingTruck", 0x69E0); 0x69E0 is the size its registrar gives. Its inheritance registrars (0x82FE75D8,
// 0x82FE7640) name cTruck and cTransforming as its parents. Its constructor (0x826B1D98) builds cTransforming at 0
// (table 0x82133CA0) and cTruck at 0x3640 (table 0x82133CF0), then its own fields from 0x68D0 (not modelled).
#ifndef UNKNOWN_CTRANSFORMINGTRUCK_H
#define UNKNOWN_CTRANSFORMINGTRUCK_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "rws/eventid.h"
#include "unknown/cTransforming.h"
#include "Vehicle/cTruck.h"

namespace unknown
{
    class cTransformingTruck : public cTransforming, public Vehicle::cTruck
    {
    public:
        // CD2 0x826B1D98; the placement factory (0x826B1C00) forwards only this.
        cTransformingTruck();
        // CD2 0x826B1BF0: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826B1AE8 / 0x826B1AF8: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x826B22C8: cTransforming slot 3; calls cCar's Term and unlinks its event id.
        virtual Fun_Runtime::RetVal Term();
        // CD2 spawning initializer 0x82FE76F8 names placement factory 0x826b1c00.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTransformingTruckClass;
        static Fun_Runtime::cClass &StaticCreateClass();

        // Vehicle-side table 0x82133CF0: slots holding an address cTruck's table (0x8201C850) does not.
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype);                                  // 13: 0x826B2318
        virtual void vf340();                                   // 340: 0x826B1C40
        // CD2 0x826B1C90: cTransforming slot 14 override that forwards to the base.
        virtual void vf338();
        // Overrides cTransforming slot 4 (0x826B2260) and, through the thunk 0x826B5C48, cVehicle slot 27.
        virtual void LeavePhysicalState();

        // The vehicle-side slots (table 0x82133CF0) whose CD2 address is not cCar's (0x8201A950). Names and signatures are
        // the bases'. Several bodies are shared with cTransformingCar by identical-code folding
        // (config/symbol_aliases.txt).
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype);                                  // 14: 0x826ABDB0
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x826B2410
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x826B2128
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x826B24E0
        virtual Fun_Runtime::RetVal TermForReuse();             // 39: 0x826ABB30
        virtual float TakeDamage(Damage::cDamage &Damage);      // 76: 0x826B55D0
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x826B4650
        virtual PHYSICS::cColData *RetCollisionData(int nIndex);                                 // 146: 0x826B1CF0
        virtual PHYSICS::cColData *RetCollisionData();                                    // 147: 0x826AB6C0
        virtual void GetLocalAABB(hkAabb *) const;              // 174: 0x826B4768
        virtual void GetWorldAABB(hkAabb *) const;              // 175: 0x826B0CE8
        virtual bool CanBeDamaged(cGameBase *pDamager);                                   // 192: 0x826B5840
        virtual bool ProcessSpecialCollisionDamage(PHYSICS::cBody *pBodyA, PHYSICS::cBody *pBodyB, hkContactPointAddedEvent &event);                                   // 223: 0x826B5860
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x826B3DE0
        virtual void vf339(unsigned char);                      // 339: 0x826AB6B8
        virtual bool CreateParts(const char **, unsigned short); // 350: 0x826B2490
        virtual void vf356();                                   // 356: 0x8288FB78
        virtual bool IsLightActive(VFX::cGlobalLight *pLight, unsigned char nLightType, unsigned char nIndex); // 382: 0x826AEF00
        virtual bool vf412();                                   // 412: 0x826B19D8
        virtual float RetRampForceMagnitude();                  // 442: 0x826AB590
        virtual float RetRampForceSpeedThreshold();             // 443: 0x826AB5E8
        virtual float RetRamExplosionSpeedThreshold();          // 444: 0x826B1C98
        virtual void TurnOnVehicleLights();                     // 452: 0x826B4030
        virtual void TurnOffVehicleLights(bool bForce);         // 453: 0x826B42E0
        virtual void CustomiseShape(hkShape **ppCollisionShape, Vehicle::cLandVehicleData *pVehicleData); // 460: 0x826B4788
        virtual void UpdateExhaustVFX(float);                   // 469: 0x826B2D30
        virtual bool IsExhaustActive(unsigned char);            // 470: 0x826AEF70
        virtual void AddVehicleLights();                        // 472: 0x826B3F28
        virtual void RemoveVehicleLights();                     // 473: 0x826B3FA0
        virtual void ResetDamagedLights();                      // 474: 0x826B37C0
        virtual void UpdateLightVFX();                          // 476: 0x826B4578
        virtual void TurnOnAfterlights();                       // 479: 0x826B39A0
        virtual void DamageAfterlights();                       // 480: 0x826B3BE8
        virtual tRenderableInfo vf492();                        // 492: 0x826B4750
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
        virtual void vf491();                                   // 491: thunk 0x826B5C18 to 0x826B2AE8
        // cTransforming's slots 15..17.
        virtual void vf15();                                    // 15: 0x826B28B8
        virtual void vf16();                                    // 16: 0x826AD7C8
        virtual void vf17();                                    // 17: 0x826B2998
        virtual void HandleEvents(RWS::CMsg &);                 // CEventHandler 5: 0x826B2320
        virtual bool CanHaveAttachedSatchelCharge(const Fun_Runtime::Vec3 &) const; // cSatchelChargeTarget 1: 0x826AB640
        // CD2 0x826B1E?? (body not modelled yet); its deleting wrapper 0x826B1FC0 and the adjustor
        // thunks that forward to it are emitted with this out-of-line destructor.
        virtual ~cTransformingTruck();

    private:
        // CD2 0x826B22C8 unlinks and unregisters this event id at 0x68D0.
        RWS::CEventId m_eventId;
        unsigned char m_unmodelled68D8[0x6900 - 0x68D8];
        // Names ours; CD2's AddVehicleLights override (0x826B3F28) passes these arrays to cVehicle::AddVehicleLight
        // with counts 10 and 6 (cTruck-relative 0x32C0/0x3300 and 0x32E8/0x3328).
        VFX::cGlobalLight *m_apLightSetAVFX[10];                // 0x6900
        VFX::cGlobalLight *m_apLightSetBVFX[6];                 // 0x6928
        Vehicle::cVehicle::tMarkerInfo m_aLightSetAInfo[10];    // 0x6940
        Vehicle::cVehicle::tMarkerInfo m_aLightSetBInfo[6];     // 0x6968
        unsigned char m_unmodelled6980[0x69E0 - 0x6980];

        CD2_LAYOUT_CHECKS(cTransformingTruck,
            CD2_SIZE(cTransformingTruck, 0x69E0)
            CD2_OFFSET(cTransformingTruck, m_eventId, 0x68D0))
    };
}

#endif // UNKNOWN_CTRANSFORMINGTRUCK_H
