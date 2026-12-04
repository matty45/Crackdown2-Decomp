// Vehicle::cPintleMount (Crackdown 2): STAND-IN, name from RuffKing (cHelicopter::m_aTurrets is a cPintleMount[2]).
// Size 0x150: cHelicopter::RetPintleMount (0x826B8B10) indexes the array with that stride. Fields not modelled.
#ifndef Vehicle_cPintleMount_H
#define Vehicle_cPintleMount_H

#include "cd2/layout.h"
#include "fun_runtime/stringc.h"
namespace Equip { class cCWWeapon; }
namespace Prop { class cPintleFaceplate; }
class cGameBase;
class cReplicatedClass;

namespace Vehicle
{
    class cPintleMount
    {
    public:
        // Reference names; CD2 car cleanup 0x826B6E70 forwards its flag to these two calls.
        void TerminateWeapon(bool);
        void TerminateFaceplate(bool);
        void Reset();
        // Reference names and argument. CD2 0x826C8D10 / 0x826C9278; cAgencySquadChopper's replication passes field
        // bases 0x12, 0x14 and 0x16 for its three mounts, two fields each, as RuffKing's helicopter does.
        void ReplicateInitialFields(int nReplicatedFieldBaseIndex);
        void ReplicateFields(int nReplicatedFieldBaseIndex);
        // RuffKing's member packs the mount's replicated yaw and pitch. CD2 0x826C9068 uses no `this` and takes the
        // ranges too: ReplicateInitialFields passes the mount's yaw, pitch and their limits, and cFixedVehicleTurret's
        // copy (0x826B7E18) its own with -180..180 for the yaw.
        static unsigned short CalculatePackedOrientation(float fYaw, float fPitch, float fMinYaw, float fMaxYaw,
            float fMinPitch, float fMaxPitch);
        // RuffKing's setters (out of line there); CD2's helicopters store the fields directly.
        void SetParentGameObject(cGameBase *pParent) { m_pParent = pParent; }
        void SetReplicationHost(cReplicatedClass *pHost) { m_pReplicationHost = pHost; }
        Equip::cCWWeapon *m_pAttachedWeapon;
        Prop::cPintleFaceplate *m_pFacePlateProp;
    private:
        unsigned char m_unmodelled8[4];
        // RuffKing's member (at +8 there). The helicopter destructors (0x826B9DE0, 0x826EFB58) destroy only this string
        // in each mount, its buffer at +0x10, size at +0x20 and capacity at +0x24.
        Fun_Runtime::cStringc m_sAttachFrameName;           // 0xC
        unsigned char m_unmodelled28[0x2C - 0x28];
    public:
        // RuffKing's member (at +0x28 there, after the string); cAgencySquadChopper::ReplicateFields (0x826F5C58)
        // stores 0, 1 and 2 here in its three mounts.
        int m_nMountIndex;                                  // 0x2C
    private:
        unsigned char m_unmodelled30[0xB4 - 0x30];
    public:
        // CD2 car cleanup clears these at +0xB4/+0xB8, agreeing with the reference members.
        cGameBase *m_pParent;
        cReplicatedClass *m_pReplicationHost;
    private:
        unsigned char m_unmodelledBC[0x150 - 0xBC];

        CD2_LAYOUT_CHECKS(cPintleMount,
            CD2_SIZE(cPintleMount, 0x150)
            CD2_OFFSET(cPintleMount, m_pAttachedWeapon, 0)
            CD2_OFFSET(cPintleMount, m_pFacePlateProp, 4)
            CD2_OFFSET(cPintleMount, m_sAttachFrameName, 0xC)
            CD2_OFFSET(cPintleMount, m_nMountIndex, 0x2C)
            CD2_OFFSET(cPintleMount, m_pParent, 0xB4)
            CD2_OFFSET(cPintleMount, m_pReplicationHost, 0xB8))
    };
}

#endif
