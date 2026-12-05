// Vehicle::cFixedVehicleTurret (Crackdown 2): STAND-IN. RuffKing's cFixedVehicleTurret.h names the class, its four
// virtuals (CD2 table 0x82001104 has four) and the fields through 0x60. CD2's constructor (0x826B7D50, out of line:
// cAgencyTank's constructor calls it) also clears words at 0x7C and 0x80, and cAgencyTank places the next member at
// +0x90, so CD2's class is 0x90 bytes; RuffKing's is 0x80. No destructor: cAgencyTank's deleting destructor does not
// call one.
#ifndef VEHICLE_CFIXEDVEHICLETURRET_H
#define VEHICLE_CFIXEDVEHICLETURRET_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"

namespace PLAYER { class cPlayer; }
namespace AI { class cAiPlayer; }
class cReplicatedClass;
class cGameBase;

namespace Vehicle
{
    class cFixedVehicleTurret
    {
    public:
        cFixedVehicleTurret();                                          // CD2 0x826B7D50
        virtual void UpdateTargetForPlayer(PLAYER::cPlayer *pPlayer);   // 0x826B80C0
        virtual void UpdateTargetForAI(AI::cAiPlayer *pAiPlayer);       // 0x826B7FF8
        virtual bool AICanFire(AI::cAiPlayer *pAiPlayer);               // 0x826B7E00
        virtual Fun_Runtime::Vec3 RetCrosshairOffset();                 // 0x826B7D28
        // RuffKing's names. CD2's ReplicateInitialFields (0x826B7E18) packs the yaw and pitch into one 16-bit field
        // (cPintleMount::CalculatePackedOrientation, the yaw over -180..180) and then sends m_bFiring, where RuffKing
        // sends two floats. CD2's ReplicateFields (0x826B7E88) takes a flag the references lack: while it is set,
        // values received from the network are not applied (the name is ours). cAgencyTank passes false.
        void ReplicateInitialFields();                                  // 0x826B7E18
        void ReplicateFields(bool bIgnoreReceived);
        // cAgencySquadChopper::ResetTurrets (0x826F7728) clears each fixed turret's aim state.
        __forceinline void Reset()
        {
            m_fTurretYaw = 0.0f;
            m_fTurretPitch = 0.0f;
            m_nResetWord = 0;
            m_nResetShort = 0;
            m_bHasTarget = false;
        }
        // RuffKing's setters; CD2 has no out-of-line copies (its SetupTurret bodies store the fields directly).
        // RuffKing passes the offset by value; CD2's SetupTurret makes no copy of it, so here it is a reference.
        void SetReplicationHost(cReplicatedClass *pHost) { m_pReplicationHost = pHost; }
        void SetParent(cGameBase *pParent) { m_pParent = pParent; }
        void SetReplicationBaseField(unsigned int nField) { m_nReplicationBaseField = nField; }
        void SetCrosshairOffset(const Fun_Runtime::Vec3 &vOffset) { m_vCrosshairOffset = vOffset; }

    public:
        float m_fTurretYaw;                                 // 0x10
        float m_fTurretPitch;
        float m_fYawRate;
        float m_fPitchRate;
        float m_fMinPitch;                                  // 0x20
        float m_fMaxPitch;
        float m_fMinYawRate;
        float m_fMaxYawRate;
        float m_fTargetYaw;                                 // 0x30
        float m_fTargetPitch;
        float m_fYawInterpRate;
        float m_fPitchInterpRate;
        bool m_bHasTarget;                                  // 0x40
        bool m_bFiring;                                     // 0x41
        Fun_Runtime::Vec3 m_vCurrentTarget;                 // 0x50
        Fun_Runtime::Vec3 m_vCrosshairOffset;               // 0x60
        unsigned int m_nReplicationBaseField;               // 0x70
        // Cleared by cAgencySquadChopper::ResetTurrets (0x826F7728); names are ours.
        unsigned int m_nResetWord;                          // 0x74
        unsigned short m_nResetShort;                       // 0x78
    private:
        unsigned char m_unmodelled7A[0x7C - 0x7A];
    public:
        // CD2 SetupTurret (0x82700238) stores its replicated-class and game-object bases here.
        cReplicatedClass *m_pReplicationHost;                // 0x7C
        cGameBase *m_pParent;                               // 0x80
    private:
        unsigned char m_unmodelled84[0x90 - 0x84];

        CD2_LAYOUT_CHECKS(cFixedVehicleTurret,
            CD2_SIZE(cFixedVehicleTurret, 0x90)
            CD2_OFFSET(cFixedVehicleTurret, m_fTurretYaw, 0x10)
            CD2_OFFSET(cFixedVehicleTurret, m_bFiring, 0x41)
            CD2_OFFSET(cFixedVehicleTurret, m_vCrosshairOffset, 0x60)
            CD2_OFFSET(cFixedVehicleTurret, m_nReplicationBaseField, 0x70)
            CD2_OFFSET(cFixedVehicleTurret, m_nResetWord, 0x74)
            CD2_OFFSET(cFixedVehicleTurret, m_nResetShort, 0x78)
            CD2_OFFSET(cFixedVehicleTurret, m_pReplicationHost, 0x7C)
            CD2_OFFSET(cFixedVehicleTurret, m_pParent, 0x80))
    };
}

#endif // VEHICLE_CFIXEDVEHICLETURRET_H
