// Damage enum names/values from the reference builds.
#ifndef DAMAGE_DAMAGE_TYPES_H
#define DAMAGE_DAMAGE_TYPES_H
namespace Damage
{
    enum eDamageType
    {
        eDamageType_Default = 0, eDamageType_Water, eDamageType_Fall,
        eDamageType_Collision, eDamageType_AgencyVehicleCollision,
        eDamageType_TransformationBlast, eDamageType_Fire, eDamageType_Explosion,
        eDamageType_Fighting, eDamageType_Firearms, eDamageType_UVLight,
        eDamageType_Acid, eMaxDamageTypes
    };
    enum eDamageImpactType
    {
        eDamageImpactType_Normal = 0, eDamageImpactType_Stun, eDamageImpactType_HighImpact, eMaxDamageImpactTypes
    };
    enum eDamageSubType
    {
        eDamageSubType_None = 0, eDamageSubType_Character_HeadShot, eDamageSubType_Character_ArmShot,
        eDamageSubType_Character_LegShot, eDamageSubType_Vehicle_PetrolCapShot, eDamageSubType_Vehicle_TyreShot,
        eDamageSubType_Vehicle_PassengerShot, eDamageSubType_Goliath_HeartShot, NUM_SUBTARGET_DAMAGE_TYPES,
        eDamageSubType_Barge = 8, eDamageSubType_Slide, eDamageSubType_GroundStrike,
        eDamageSubType_GroundStrikeThrough, eDamageSubType_VoleDetonate, eDamageSubType_Punt, eDamageSubType_Stamp,
        eDamageSubType_ThrownObject, eDamageSubType_PropH2H, eDamageSubType_H2HCombo, eDamageSubType_UVHover,
        eDamageSubType_Explosion, eDamageSubType_DestroyedTurret, eDamageSubType_ChopperBlade, eDamageSubType_Harpoon,
        // Not in the reference builds (Burn's list ends here); the name is ours. cProp's UV-light damage effect
        // (0x8272B540) handles 19 and 23 alike, as a blast.
        eDamageSubType_UVExplosion = 23
    };
    enum eDamageActivator
    {
        eDamageActivator_None = 0, eDamageActivator_Firearms,
        eDamageActivator_Strength, eDamageActivator_Driving,
        eDamageActivator_Explosives, eMaxDamageActivators
    };
}
#endif
