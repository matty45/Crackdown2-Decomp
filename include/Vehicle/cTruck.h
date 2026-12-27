// Vehicle::cTruck (Crackdown 2): base cCar (RuffKing; CD2 inheritance registrar 0x82FE9510), size 0x3290 (registrar and
// StaticCreateClass). CD2's has a load bay (cLoadBay.h) that RuffKing's lacks.
#ifndef VEHICLE_CTRUCK_H
#define VEHICLE_CTRUCK_H

#include "rws/attributes.h"
#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/retval.h"
#include "Vehicle/cCar.h"
#include "Vehicle/cLoadBay.h"
#include "fun_runtime/mtx.h"

class hkRigidBody;

namespace Vehicle
{
    class cTruck : public cCar
    {
    public:
        // Name, base, overrides and size (0x4B0, no fields of its own) from RuffKing. CD2's MakeNew (0x826CB3D8) calls
        // cCarPrototype's constructor and then stores this class's tables, so the constructor is inline.
        class cTruckPrototype : public cCar::cCarPrototype
        {
        public:
            cTruckPrototype(const RWS::CAttributePacket &packet) : cCarPrototype(packet) {}
            virtual ~cTruckPrototype();
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            CD2_LAYOUT_CHECKS(cTruckPrototype,
                CD2_SIZE(cTruckPrototype, 0x4B0))
        };

        cTruck();
        // CD2's table 0x8201C850 holds 0x8232EBA8 at slot 13, where cCar's holds 0x826B6940 (which it calls first).
        virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype);
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // CD2 primary slot 18, 0x826CB638
        void RemoveWedge();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 0x826CB3D8, registered by the class-factory registrar (0x82FE9578).
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTruckClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;

        // The other slots where CD2's table (0x8201C850, 499 slots) holds an address cCar's (0x8201A950) does not.
        // RuffKing's cTruck overrides ~cTruck, Term, EnterPhysicalState, LeavePhysicalState, TickUpdate,
        // OverrideProfileParams, ActionUpdate and SpawnExhaustVFX; slots 488, 489, 493 and 494 keep cCar's placeholder
        // names (RuffKing's other overrides, SetUpAdditionalPointsOfInterest, SetupWedge, UpdateWheelMatrices and
        // SetAxle, are not tied to them yet).
        virtual ~cTruck();                                      // CD2 0x82233420 (deleting: 0x8231DCC8)
        virtual Fun_Runtime::RetVal Term();                     // 6: 0x823492C0
        virtual bool EnterPhysicalState();                      // 7: 0x8224FB80
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x8233BC18
        virtual void LeavePhysicalState();                      // 27: 0x8221B638
        virtual void OverrideProfileParams();                   // 447: 0x8234B1D8
        virtual void ActionUpdate(float fDeltaTime);            // 448: 0x826CB668
        virtual bool SpawnExhaustVFX();                         // 468: 0x826CBB68
        virtual void vf488();                                   // 488: 0x8232E810
        virtual void vf489();                                   // 489: 0x826CBEE0
        virtual void vf493();                                   // 493: 0x8221D790
        virtual void vf494();                                   // 494: 0x826CB7B8

    protected:
        // cTruck's own virtuals, slots 495..498: RuffKing's four (the only ones it adds), in its order.
        virtual void SetMidFrontLeftWheelMatrix(Fun_Runtime::Mtx &Matrix);     // 495: 0x82236DB8
        virtual void SetMidFrontRightWheelMatrix(Fun_Runtime::Mtx &Matrix);    // 496: 0x82349E80
        virtual void SetMidBackLeftWheelMatrix(Fun_Runtime::Mtx &Matrix);      // 497: 0x8234A0D0
        virtual void SetMidBackRightWheelMatrix(Fun_Runtime::Mtx &Matrix);     // 498: 0x826CB918

    protected:
        // RuffKing field name and access; CD2 RemoveWedge and cTransformingTruck's LeavePhysicalState use it.
        hkRigidBody *m_pWedgeRigidBody;
    private:
        cLoadBay m_LoadBay;                                     // 0x3080

        CD2_LAYOUT_CHECKS(cTruck,
            CD2_SIZE(cTruck, 0x3290)
            CD2_OFFSET(cTruck, m_LoadBay, 0x3080)
            CD2_OFFSET(cTruck, m_pWedgeRigidBody, 0x3070))
    };
}

#endif
