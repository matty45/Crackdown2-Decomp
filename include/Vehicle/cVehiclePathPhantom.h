// Vehicle::cVehiclePathPhantom (STAND-IN): RuffKing's names and virtual order. CD2's constructor (0x82707E38) stores the
// table 0x821394B8, null at 0x2B0, 1.0 at 0x2B4 and zero at 0x2C0..0x2CC; m_bDirectionToUse is RuffKing's.
#ifndef VEHICLE_CVEHICLEPATHPHANTOM_H
#define VEHICLE_CVEHICLEPATHPHANTOM_H

#include "PHYSICS/cObjectPathPhantom.h"

namespace Vehicle
{
    class cVehicle;

    class cVehiclePathPhantom : public PHYSICS::cObjectPathPhantom
    {
    public:
        cVehiclePathPhantom();
        // Inline: CD2's table shares cObjectPathPhantom's deleting destructor (0x82707EA0).
        virtual ~cVehiclePathPhantom() {}
        virtual Fun_Runtime::RetVal Init(cVehicle *pOwner, float fMinRange, float fMaxRange, float fTimeAhead,
            unsigned int nCollisionLayer, float fWidthMultiplier);

    protected:
        virtual void OnGameObjectEnter(cGameBase *pGB);
        virtual bool IsValidObject(cGameBase *pGB);
        virtual float CalcWidth();
        virtual Fun_Runtime::Vec3 CalcDirection();

    public:
        cVehicle *m_pSensingVehicle;
        float m_fWidthMultiplier;
        Fun_Runtime::Vec3 m_vDirectionToUse;
        bool m_bDirectionToUse;

        CD2_LAYOUT_CHECKS(cVehiclePathPhantom,
            CD2_SIZE(cVehiclePathPhantom, 0x2E0)
            CD2_OFFSET(cVehiclePathPhantom, m_pSensingVehicle, 0x2B0)
            CD2_OFFSET(cVehiclePathPhantom, m_fWidthMultiplier, 0x2B4)
            CD2_OFFSET(cVehiclePathPhantom, m_vDirectionToUse, 0x2C0)
            CD2_OFFSET(cVehiclePathPhantom, m_bDirectionToUse, 0x2D0))
    };
}

#endif // VEHICLE_CVEHICLEPATHPHANTOM_H
