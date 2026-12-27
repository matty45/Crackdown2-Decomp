// PHYSICS::cPickupProfile (Crackdown 2): STAND-IN for the class statics only (MakeNew 0x8270CD10, from its registrars in CD2's
// initializer run); RuffKing names the class in cPickupProfile.obj. No layout or virtuals are modelled yet.
#ifndef PHYSICS_CPICKUPPROFILE_H
#define PHYSICS_CPICKUPPROFILE_H

#include "fun_runtime/class.h"
#include "rws/attributes.h"

namespace PHYSICS
{
    // RuffKing's enumeration as far as ePU_QuadDamagePU (its online orbs follow there). CD2's GetVFXData (0x82709FC0) gives
    // the other pickup types the entries from 14 on.
    enum ePickUpVFX
    {
        ePU_AgilityMarker1 = 0,
        ePU_AgilityMarker2,
        ePU_AgilityMarker3,
        ePU_AgilityMarker4,
        ePU_AgilityMarkerFade,
        ePU_HiddenPackage,
        ePU_HiddenPackageCollected,
        ePU_RocketTagOrb,
        ePU_RocketTagOrbCollected,
        ePU_InvisibilityPU,
        ePU_InvulnerabilityPU,
        ePU_QuadDamagePU,
        ePU_MaxVFX = 28,
    };

    // RuffKing names CAttributeHandler as the primary base; CD2 0x8270CD10
    // constructs only its 0x18 bytes. The allocation-policy base has no retail state.
    class cPickupProfile : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 table 0x82002EFC, slot 11.
        virtual const char *RetClassName() const;
        virtual void Destruct(); // CD2 primary slot 12, shared empty body.
        virtual ~cPickupProfile();
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual bool HandleDataInNewDesignBuild() { return true; }
        // CD2 expands both static-array reset loops into its factory.
        cPickupProfile(const RWS::CAttributePacket &);
        // RuffKing's names (out of line there); CD2 reads the statics in their callers.
        static int RetEffectID(int nIndex) { return m_aEffectID[nIndex]; }
        static float RetPowerupVFXScale() { return ms_fPowerupVFXScale; }
        static float RetExtraPowerupVFXScale() { return ms_fExtraPowerupVFXScale; }
        static float RetBounceFraction() { return ms_fBounceFraction; }
        static float RetMinBounceVelocitySq() { return ms_fMinBounceVelocity * ms_fMinBounceVelocity; }
        static float RetPickupRadiusOnFoot(int nType) { return ms_aPickupColData[nType].fRadiusOnFoot; }
        static float RetPickupHeightOnFoot(int nType) { return ms_aPickupColData[nType].fHeightOnFoot; }
        static float RetPickupRadiusInVehicle(int nType) { return ms_aPickupColData[nType].fRadiusInVehicle; }
    protected:
        // Reference member names; CD2's factory resets 28 entries, rather
        // than the smaller effect/collision sets in RuffKing.
        static int m_aEffectID[28];
        struct tPickupCollisionData
        {
            float fRadiusOnFoot;
            float fHeightOnFoot;
            float fRadiusInVehicle;
        };
        static tPickupCollisionData ms_aPickupColData[28];
        // RuffKing's names, types and order; HandleAttributes writes them. CD2 has a second respawn time and effect scale,
        // for the ten power-ups RuffKing lacks (types 12 to 21); those two names are ours.
        static float ms_fBounceFraction;            // 0x83099AC8
        static float ms_fMinBounceVelocity;         // 0x83099ACC
        static float ms_fCantPickupTime;            // 0x83099AD0
        static unsigned int ms_nPURespawnTime;      // 0x83099AD4
        static float ms_fPowerupVFXScale;           // 0x83099AD8
        static unsigned int ms_nExtraPURespawnTime; // 0x83099ADC
        static float ms_fExtraPowerupVFXScale;      // 0x83099AE0
        CD2_LAYOUT_CHECKS(cPickupProfile, CD2_SIZE(cPickupProfile, 0x18))
    };
}

#endif // PHYSICS_CPICKUPPROFILE_H
