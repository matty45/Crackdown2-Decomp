// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "Vehicle/cVehicleWeaponProfile.h"
#include "rws/classfactory.h"

namespace Vehicle
{
    // CD2 0x8309AA58..0x8309AAA8 (.data) and 0x83800E0C/0x83800E10 (.bss).
    float cVehicleWeaponProfile::m_fMachineGunCarCamSpeed = 2.0f;
    float cVehicleWeaponProfile::m_fRocketGunCarCamSpeed = 1.1f;
    float cVehicleWeaponProfile::m_fMachineGunCarAccuracy = 0.025f;
    float cVehicleWeaponProfile::m_fRocketGunCarAccuracy = 0.1f;
    int cVehicleWeaponProfile::m_nRocketGunCarExplosivelevel = 1;
    float cVehicleWeaponProfile::m_fGunCarLookSpringTimeout = 1.0f;
    float cVehicleWeaponProfile::m_fGunCarFireWeaponLookSpringTimeout = 1.0f;
    float cVehicleWeaponProfile::m_fRocketGunCarRocketSpeed = 50.0f;
    int cVehicleWeaponProfile::m_fRocketGunCarMuzzleEffectID = -1;
    int cVehicleWeaponProfile::m_fMachineGunCarMuzzleEffectID = -1;
    int cVehicleWeaponProfile::m_fMachineGunShellEffectID = -1;
    Equip::cBulletData *cVehicleWeaponProfile::m_pBulletData = 0;
    float cVehicleWeaponProfile::m_fMachineGunCarCrosshairHeight = 0.7f;
    float cVehicleWeaponProfile::m_fRocketGunCarCrosshairHeight = 0.25f;
    float cVehicleWeaponProfile::m_fMachineGunCarLookSpringSpeed = 4.0f;
    float cVehicleWeaponProfile::m_fRocketGunCarLookSpringSpeed = 2.0f;
    float cVehicleWeaponProfile::m_fRocketGunCarSelfDamageTweak = 0.5f;
    float cVehicleWeaponProfile::m_fRocketGunCarMinCameraAng = 0.1f;
    float cVehicleWeaponProfile::m_fMachineGunCarMinCameraAng = -0.2f;
    float cVehicleWeaponProfile::m_fRocketGunCarTurretModelLag = 0.05f;
    float cVehicleWeaponProfile::m_fMachineGunCarTurretModelLag = 1.0f;
    float cVehicleWeaponProfile::m_fPintleChopperTurretMinAngle = -0.86f;
    GOM::cObjectPrototype *cVehicleWeaponProfile::m_pRocketProto = 0;

    const char *cVehicleWeaponProfile::RetClassName() const
    {
        return "cVehicleWeaponProfile";
    }

    RWS::CAttributeHandler *cVehicleWeaponProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        cVehicleWeaponProfile *p = new cVehicleWeaponProfile();
        return p;
    }

    static RWS::CClassFactory::CRegistrar cVehicleWeaponProfileRegistrar(
        "cVehicleWeaponProfile", cVehicleWeaponProfile::MakeNew, 0x18, false);
}
