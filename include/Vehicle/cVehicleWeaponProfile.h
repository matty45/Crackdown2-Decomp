#ifndef Vehicle_cVehicleWeaponProfile_H
#define Vehicle_cVehicleWeaponProfile_H

#include "rws/attributes.h"
#include "cd2/layout.h"

namespace Equip { class cBulletData; }
namespace GOM { class cObjectPrototype; }

namespace Vehicle
{
    class cVehicleWeaponProfile : public RWS::CAttributeHandler
    {
        // RuffKing's statics, in its order. CD2's HandleAttributes (0x826E1190) stores commands 0..22 to the .data words
        // 0x8309AA58..0x8309AAA8 in this order (the two pointers live in .bss), which hold these defaults.
    private:
        static float m_fMachineGunCarCamSpeed;
        static float m_fRocketGunCarCamSpeed;
        static float m_fMachineGunCarAccuracy;
        static float m_fRocketGunCarAccuracy;
        static int m_nRocketGunCarExplosivelevel;
        static float m_fGunCarLookSpringTimeout;
        static float m_fGunCarFireWeaponLookSpringTimeout;
        static float m_fRocketGunCarRocketSpeed;
        static int m_fRocketGunCarMuzzleEffectID;
        static int m_fMachineGunCarMuzzleEffectID;
        static int m_fMachineGunShellEffectID;
        static Equip::cBulletData *m_pBulletData;
        static float m_fMachineGunCarCrosshairHeight;
        static float m_fRocketGunCarCrosshairHeight;                   // CD2 0x8309AA88
        static float m_fMachineGunCarLookSpringSpeed;
        static float m_fRocketGunCarLookSpringSpeed;
        static float m_fRocketGunCarSelfDamageTweak;
        static float m_fRocketGunCarMinCameraAng;
        static float m_fMachineGunCarMinCameraAng;
        static float m_fRocketGunCarTurretModelLag;
        static float m_fMachineGunCarTurretModelLag;
        static float m_fPintleChopperTurretMinAngle;
        static GOM::cObjectPrototype *m_pRocketProto;

    public:
        virtual const char *RetClassName() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's accessor. CD2 has no out-of-line copy: its callers load the static directly.
        static float RetRocketGunCarCrosshairHeight() { return m_fRocketGunCarCrosshairHeight; }
        // CD2: cVehicleWeaponProfile's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x826E1190
    };
}

#endif
