#ifndef VFX_cVFXPriorityTable_H
#define VFX_cVFXPriorityTable_H

#include "rws/attributes.h"
#include "cd2/layout.h"

namespace VFX
{
    // RuffKing's enumeration. CD2's effect owners pass the matching entries: 8 cLift, 11 cRenegadeOrb, 13 cOnlineOrb,
    // 47 cGrenade, 49 cSmokeGrenade, 50 cHWProjectile, 53 cPulseRifle, 54 cProxMine, 72 cSupplyValve.
    enum eVFXType
    {
        eVFXType_AgencyGarage = 0,
        eVFXType_SupplyPoint,
        eVFXType_StuntZone,
        eVFXType_RaceCheckpoint,
        eVFXType_CheckpointPassThrough,
        eVFXType_AgencyPickup,
        eVFXType_AgilityPickup,
        eVFXType_WeaponPickup,
        eVFXType_LiftZone,
        eVFXType_Powerup,
        eVFXType_TagOrb,
        eVFXType_RenegadeOrb,
        eVFXType_AudioLog,
        eVFXType_OnlineOrb,
        eVFXType_BlownTyre,
        eVFXType_Sparks,
        eVFXType_VehicleCollision,
        eVFXType_EngineHaze,
        eVFXType_EngineSmokeFire,
        eVFXType_TyreSkid,
        eVFXType_Exhaust,
        eVFXType_ExhaustFlame,
        eVFXType_ExhaustPop,
        eVFXType_LightTrails,
        eVFXType_VehicleTransformation,
        eVFXType_VehicleGlass,
        eVFXType_Blood,
        eVFXType_Swimming,
        eVFXType_LedgeGrabbing,
        eVFXType_JumpLanding,
        eVFXType_Footsteps,
        eVFXType_DefaultGlow,
        eVFXType_AbsorbGlow,
        eVFXType_WaterDrip,
        eVFXType_CharacterFire,
        eVFXType_H2HHit,
        eVFXType_ArmourHit,
        eVFXType_RunTrails,
        eVFXType_AgentBarge,
        eVFXType_AgentWingsuit,
        eVFXType_AgentPowerDown,
        eVFXType_AgentTransformation,
        eVFXType_AgentRespawn,
        eVFXType_CharacterDeath,
        eVFXType_Explosion,
        eVFXType_MuzzleFlash,
        eVFXType_Cartridge,
        eVFXType_GrenadeTrail,
        eVFXType_GrenadeFuseDelay,
        eVFXType_SmokeGrenade,
        eVFXType_RocketTrail,
        eVFXType_HitEffect,
        eVFXType_BulletTrail,
        eVFXType_PulseRiflePulse,
        eVFXType_ProxMine,
        eVFXType_SkillPickup,
        eVFXType_SkillCollected,
        eVFXType_WaterSplash,
        eVFXType_PropDestroyed,
        eVFXType_PropBroken,
        eVFXType_PropExplosive,
        eVFXType_PropVFX,
        eVFXType_LaunchPad,
        eVFXType_LaunchPadTrail,
        eVFXType_FreakWindowBurst,
        eVFXType_FreakEmerge,
        eVFXType_AUToWFDRT,
        eVFXType_BeaconImpact,
        eVFXType_BeaconCoverEject,
        eVFXType_SWGTExplode,
        eVFXType_SWGTGlow,
        eVFXType_BeaconShock,
        eVFXType_SupplyValveBreakOff,
        eVFXType_PowerPlateLanding,
        eVFXType_PowerPlateHit,
        eVFXType_Max,
    };

    // Burn's class, whose default constructor is inline there.
    class cVFXPriority
    {
    public:
        cVFXPriority();
        float m_fPriority;
        bool m_bUsePriority;

        CD2_LAYOUT_CHECKS(cVFXPriority,
            CD2_SIZE(cVFXPriority, 8)
            CD2_OFFSET(cVFXPriority, m_bUsePriority, 4))
    };

    class cVFXPriorityTable : public RWS::CAttributeHandler
    {
    public:
        // CD2's deleting wrapper inlines the destructor and stores the derived vptr.
        virtual ~cVFXPriorityTable() {}
        virtual const char *RetClassName() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2: cVFXPriorityTable's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x822CBFC8
        virtual bool HandleDataInNewDesignBuild(); // 9: 0x8288FB78
        // RuffKing's inline; CD2 expands it in every caller of cParticleEffectManager::SpawnParticleEffect.
        static float RetPriority(eVFXType eType) { return m_aVFXPriority[eType].m_fPriority; }

        // RuffKing's name; CD2 0x838F79A8. Protected there: public here for the LTCG model, as other statics are.
        static cVFXPriority m_aVFXPriority[eVFXType_Max];

    public:
        CD2_LAYOUT_CHECKS(cVFXPriorityTable, CD2_SIZE(cVFXPriorityTable, 0x18))
    };
}

#endif
