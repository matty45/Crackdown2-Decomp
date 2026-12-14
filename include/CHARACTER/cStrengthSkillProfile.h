// CHARACTER::cStrengthSkillProfile: strength/combat parameters loaded from RWS attributes.
// Layout from the RuffKing PDB (it derives from a cNonGameBase whose own members are 0x30 larger than CD2's); every
// member offset below is RuffKing's minus 0x30 and agrees with the stores in CD2's HandleAttributes (0x8255A788) and
// with the destructor (the cString at 0x7C, the CEventId at 0x98) and MakeNew's allocation size (0x414).
#ifndef CHARACTER_cStrengthSkillProfile_H
#define CHARACTER_cStrengthSkillProfile_H

#include "cd2/layout.h"
#include "gom/non_game_base.h"
#include "fun_runtime/string.h"
#include "rws/eventid.h"

namespace CHARACTER
{
    struct tThrowSetupData
    {
        float m_fThrowMinArcHeight;                // 0x0
        float m_fThrowMaxArcHeight;                // 0x4
        float m_fThrowMinArcInterpolationDistance; // 0x8
        float m_fThrowMaxDistance;                 // 0xC
        float m_fThrowMinVelocityHardLock;         // 0x10
        float m_fThrowVelocityFreeAim;             // 0x14
    };

    class cStrengthSkillProfile : public cNonGameBase
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual Fun_Runtime::RetVal Term();
        virtual void HandleAttributes(const RWS::CAttributePacket &);

        enum LoadParameterTypes
        {
            CMD_Msg_Return_Self = 0,
            CMD_Max_Lift_Mass = 1,
            CMD_Max_Push_Mass = 2,
            CMD_Character_Interaction_Strength = 3,
            CMD_LiftMassMultiForCarryEffectDownScaling = 4,
            CMD_UpperHand2HandDist = 5,
            CMD_AttackStrength = 6,
            CMD_BargeAttackStrength = 7,
            CMD_NPCPropAttackStrength = 8,
            CMD_AttackHighImpact = 9,
            CMD_StompAtk_HighImpact = 10,
            CMD_StandardAtkHigh_HighImpact = 11,
            CMD_StandardAtkLow_HighImpact = 12,
            CMD_RushAtkHigh_HighImpact = 13,
            CMD_RushAtkLow_HighImpact = 14,
            CMD_RushAtkHigh_VelBoost = 15,
            CMD_RushAtkHigh_RunningTargetVelBoost = 16,
            CMD_StompAttackForceMin_0 = 17,
            CMD_StompAttackForceMax_0 = 18,
            CMD_StompAttackMass_0 = 19,
            CMD_StompAttackForceMin_1 = 20,
            CMD_StompAttackForceMax_1 = 21,
            CMD_StompAttackMass_1 = 22,
            CMD_StompAttackForceMin_2 = 23,
            CMD_StompAttackForceMax_2 = 24,
            CMD_StompAttackMass_2 = 25,
            CMD_StompAttackForceMin_3 = 26,
            CMD_StompAttackForceMax_3 = 27,
            CMD_StompAttackMass_3 = 28,
            CMD_StompAttackForceMin_4 = 29,
            CMD_StompAttackForceMax_4 = 30,
            CMD_StompAttackMass_4 = 31,
            CMD_StompAttackForceMin_5 = 32,
            CMD_StompAttackForceMax_5 = 33,
            CMD_StompAttackMass_5 = 34,
            CMD_StompAttackMinVerticalAngle = 35,
            CMD_StompAttackMaxVerticalAngle = 36,
            CMD_StompAttackMinHorazontalAngle = 37,
            CMD_StompAttackMaxHorazontalAngle = 38,
            CMD_StandLowAttackForceMin_0 = 39,
            CMD_StandLowAttackForceMax_0 = 40,
            CMD_StandLowAttackMass_0 = 41,
            CMD_StandLowAttackForceMin_1 = 42,
            CMD_StandLowAttackForceMax_1 = 43,
            CMD_StandLowAttackMass_1 = 44,
            CMD_StandLowAttackForceMin_2 = 45,
            CMD_StandLowAttackForceMax_2 = 46,
            CMD_StandLowAttackMass_2 = 47,
            CMD_StandLowAttackForceMin_3 = 48,
            CMD_StandLowAttackForceMax_3 = 49,
            CMD_StandLowAttackMass_3 = 50,
            CMD_StandLowAttackForceMin_4 = 51,
            CMD_StandLowAttackForceMax_4 = 52,
            CMD_StandLowAttackMass_4 = 53,
            CMD_StandLowAttackForceMin_5 = 54,
            CMD_StandLowAttackForceMax_5 = 55,
            CMD_StandLowAttackMass_5 = 56,
            CMD_StandLowAttackMinVerticalAngle = 57,
            CMD_StandLowAttackMaxVerticalAngle = 58,
            CMD_StandLowAttackMinHorazontalAngle = 59,
            CMD_StandLowAttackMaxHorazontalAngle = 60,
            CMD_StandHighAttackForceMin_0 = 61,
            CMD_StandHighAttackForceMax_0 = 62,
            CMD_StandHighAttackMass_0 = 63,
            CMD_StandHighAttackForceMin_1 = 64,
            CMD_StandHighAttackForceMax_1 = 65,
            CMD_StandHighAttackMass_1 = 66,
            CMD_StandHighAttackForceMin_2 = 67,
            CMD_StandHighAttackForceMax_2 = 68,
            CMD_StandHighAttackMass_2 = 69,
            CMD_StandHighAttackForceMin_3 = 70,
            CMD_StandHighAttackForceMax_3 = 71,
            CMD_StandHighAttackMass_3 = 72,
            CMD_StandHighAttackForceMin_4 = 73,
            CMD_StandHighAttackForceMax_4 = 74,
            CMD_StandHighAttackMass_4 = 75,
            CMD_StandHighAttackForceMin_5 = 76,
            CMD_StandHighAttackForceMax_5 = 77,
            CMD_StandHighAttackMass_5 = 78,
            CMD_StandHighAttackMinVerticalAngle = 79,
            CMD_StandHighAttackMaxVerticalAngle = 80,
            CMD_StandHighAttackMinHorazontalAngle = 81,
            CMD_StandHighAttackMaxHorazontalAngle = 82,
            CMD_RushLowAttackForceMin_0 = 83,
            CMD_RushLowAttackForceMax_0 = 84,
            CMD_RushLowAttackMass_0 = 85,
            CMD_RushLowAttackForceMin_1 = 86,
            CMD_RushLowAttackForceMax_1 = 87,
            CMD_RushLowAttackMass_1 = 88,
            CMD_RushLowAttackForceMin_2 = 89,
            CMD_RushLowAttackForceMax_2 = 90,
            CMD_RushLowAttackMass_2 = 91,
            CMD_RushLowAttackForceMin_3 = 92,
            CMD_RushLowAttackForceMax_3 = 93,
            CMD_RushLowAttackMass_3 = 94,
            CMD_RushLowAttackForceMin_4 = 95,
            CMD_RushLowAttackForceMax_4 = 96,
            CMD_RushLowAttackMass_4 = 97,
            CMD_RushLowAttackForceMin_5 = 98,
            CMD_RushLowAttackForceMax_5 = 99,
            CMD_RushLowAttackMass_5 = 100,
            CMD_RushLowAttackMinVerticalAngle = 101,
            CMD_RushLowAttackMaxVerticalAngle = 102,
            CMD_RushLowAttackMinHorazontalAngle = 103,
            CMD_RushLowAttackMaxHorazontalAngle = 104,
            CMD_RushHighAttackForceMin_0 = 105,
            CMD_RushHighAttackForceMax_0 = 106,
            CMD_RushHighAttackMass_0 = 107,
            CMD_RushHighAttackForceMin_1 = 108,
            CMD_RushHighAttackForceMax_1 = 109,
            CMD_RushHighAttackMass_1 = 110,
            CMD_RushHighAttackForceMin_2 = 111,
            CMD_RushHighAttackForceMax_2 = 112,
            CMD_RushHighAttackMass_2 = 113,
            CMD_RushHighAttackForceMin_3 = 114,
            CMD_RushHighAttackForceMax_3 = 115,
            CMD_RushHighAttackMass_3 = 116,
            CMD_RushHighAttackForceMin_4 = 117,
            CMD_RushHighAttackForceMax_4 = 118,
            CMD_RushHighAttackMass_4 = 119,
            CMD_RushHighAttackForceMin_5 = 120,
            CMD_RushHighAttackForceMax_5 = 121,
            CMD_RushHighAttackMass_5 = 122,
            CMD_RushHighAttackMinVerticalAngle = 123,
            CMD_RushHighAttackMaxVerticalAngle = 124,
            CMD_RushHighAttackMinHorazontalAngle = 125,
            CMD_RushHighAttackMaxHorazontalAngle = 126,
            CMD_ShoulderChargeAttackForceMin_0 = 127,
            CMD_ShoulderChargeAttackForceMax_0 = 128,
            CMD_ShoulderChargeSlowdownMin_0 = 129,
            CMD_ShoulderChargeSlowdownMax_0 = 130,
            CMD_ShoulderChargeAttackMass_0 = 131,
            CMD_ShoulderChargeAttackForceMin_1 = 132,
            CMD_ShoulderChargeAttackForceMax_1 = 133,
            CMD_ShoulderChargeSlowdownMin_1 = 134,
            CMD_ShoulderChargeSlowdownMax_1 = 135,
            CMD_ShoulderChargeAttackMass_1 = 136,
            CMD_ShoulderChargeAttackForceMin_2 = 137,
            CMD_ShoulderChargeAttackForceMax_2 = 138,
            CMD_ShoulderChargeSlowdownMin_2 = 139,
            CMD_ShoulderChargeSlowdownMax_2 = 140,
            CMD_ShoulderChargeAttackMass_2 = 141,
            CMD_ShoulderChargeAttackForceMin_3 = 142,
            CMD_ShoulderChargeAttackForceMax_3 = 143,
            CMD_ShoulderChargeSlowdownMin_3 = 144,
            CMD_ShoulderChargeSlowdownMax_3 = 145,
            CMD_ShoulderChargeAttackMass_3 = 146,
            CMD_ShoulderChargeAttackForceMin_4 = 147,
            CMD_ShoulderChargeAttackForceMax_4 = 148,
            CMD_ShoulderChargeSlowdownMin_4 = 149,
            CMD_ShoulderChargeSlowdownMax_4 = 150,
            CMD_ShoulderChargeAttackMass_4 = 151,
            CMD_ShoulderChargeAttackForceMin_5 = 152,
            CMD_ShoulderChargeAttackForceMax_5 = 153,
            CMD_ShoulderChargeSlowdownMin_5 = 154,
            CMD_ShoulderChargeSlowdownMax_5 = 155,
            CMD_ShoulderChargeAttackMass_5 = 156,
            CMD_ShoulderChargeAttackMinVerticalAngle = 157,
            CMD_ShoulderChargeAttackMaxVerticalAngle = 158,
            CMD_ShoulderChargeAttackMinHorazontalAngle = 159,
            CMD_ShoulderChargeAttackMaxHorazontalAngle = 160,
            CMD_GroundStrikeMinSpeed = 161,
            CMD_GroundStrikeMaxSpeed = 162,
            CMD_GroundStrikeMinForce = 163,
            CMD_GroundStrikeMaxForce = 164,
            CMD_GroundStrikeMinForceRadius = 165,
            CMD_GroundStrikeMaxForceRadius = 166,
            CMD_GroundStrikeMinDamage = 167,
            CMD_GroundStrikeMaxDamage = 168,
            CMD_GroundStrikeMinDamageRadius = 169,
            CMD_GroundStrikeMaxDamageRadius = 170,
            CMD_GroundStrikeAccelDownTweak = 171,
            CMD_ThrowRandomRotation = 172,
            CMD_ThrowMinArcHeight = 173,
            CMD_ThrowMaxArcHeight = 174,
            CMD_ThrowStartDistArcInterpolation = 175,
            CMD_ThrowMaxDistance = 176,
            CMD_ThrowMinVelocity = 177,
            CMD_FreeAimVelocity = 178,
            CMD_Grenade_ThrowMinArcHeight = 179,
            CMD_Grenade_ThrowMaxArcHeight = 180,
            CMD_Grenade_ThrowStartDistArcInterpolation = 181,
            CMD_Grenade_ThrowMaxDistance = 182,
            CMD_Grenade_ThrowMinVelocity = 183,
            CMD_Grenade_FreeAimVelocity = 184,
            CMD_ThrowVelocityIncrementMaxTime = 185,
            CMD_ThrowVelocityMin_0 = 186,
            CMD_ThrowVelocityMax_0 = 187,
            CMD_ThrowMass_0 = 188,
            CMD_ThrowVelocityMin_1 = 189,
            CMD_ThrowVelocityMax_1 = 190,
            CMD_ThrowMass_1 = 191,
            CMD_ThrowVelocityMin_2 = 192,
            CMD_ThrowVelocityMax_2 = 193,
            CMD_ThrowMass_2 = 194,
            CMD_ThrowVelocityMin_3 = 195,
            CMD_ThrowVelocityMax_3 = 196,
            CMD_ThrowMass_3 = 197,
            CMD_ThrowVelocityMin_4 = 198,
            CMD_ThrowVelocityMax_4 = 199,
            CMD_ThrowMass_4 = 200,
            CMD_ThrowVelocityMin_5 = 201,
            CMD_ThrowVelocityMax_5 = 202,
            CMD_ThrowMass_5 = 203,
            CMD_FIREDAMAGE_MODIFIER = 204,
            CMD_MAX_HEALTH = 205,
            CMD_CURRENT_HEALTH = 206,
            CMD_DEATH_LIMBO_TIME = 207,
            CMD_MinNumFlinchFrames = 208,
            CMD_MaxNumFlinchFrames = 209,
            CMD_MinNumFlinchDisabledFrames = 210,
            CMD_MaxNumFlinchDisabledFrames = 211,
            CMD_DisableCharacterFlinch = 212,
            CMD_DisableMovementFlinch = 213,
            CMD_DisableDamageReactionWhileStunned = 214,
            CMD_NumFramesDisabledDamageReactionPostStunned = 215,
            CMD_DisableArmShots = 216,
            CMD_DisableArmShotsIfOnlyOneWeapon = 217,
            CMD_ForceThreshhold = 218,
            CMD_MainFireArmFlinchThreshhold = 219,
            CMD_HeadFireArmFlinchThreshhold = 220,
            CMD_ArmFireArmFlinchThreshhold = 221,
            CMD_LegFireArmFlinchThreshhold = 222,
            CMD_MainCollisionFlinchThreshhold = 223,
            CMD_MainFireArmRagdollThreshhold = 224,
            CMD_MainFightingRagdollThreshhold = 225,
            CMD_MainCollisionRagdollThreshhold = 226,
            CMD_MainFireArmDamageThreshhold = 227,
            CMD_HeadFireArmDamageThreshhold = 228,
            CMD_ArmFireArmDamageThreshhold = 229,
            CMD_LegFireArmDamageThreshhold = 230,
            CMD_MainCollisionDamageThreshhold = 231,
            CMD_RagdollCollisionDamageModifier = 232,
            SIZE_ATTRIBUTE = 233,
            LAST_ATTRIBUTE = 2147483647,
        };

    protected:
        Fun_Runtime::cString m_sProfileName; // 0x7C
        RWS::CEventId m_Msg_Return_Self;     // 0x98
    public:
        float m_fMaxLiftMass;                            // 0xA0
        float m_fMaxPushMass;                            // 0xA4
        float m_fPushStrength;                           // 0xA8
        float m_fCharacterInteractionStrength;           // 0xAC
        float m_fLiftMassMultiForCarryEffectDownScaling; // 0xB0
        float m_fUpperHand2HandRadiusMul;                // 0xB4
        float m_fAttackStrength;                         // 0xB8
        float m_fBargeAttackStrength;                    // 0xBC
        float m_fNPCPropAttackStrength;                  // 0xC0
        float m_fAttackForceMin[6][6];                   // 0xC4
        float m_fAttackForceMax[6][6];                   // 0x154
        float m_fAttackMass[6][6];                       // 0x1E4
        float m_fAttackMinVerticalAngle[6];              // 0x274
        float m_fAttackMaxVerticalAngle[6];              // 0x28C
        float m_fAttackMinHorazontalAngle[6];            // 0x2A4
        float m_fAttackMaxHorazontalAngle[6];            // 0x2BC
        float m_fBargeSpeedReductionMin[6];              // 0x2D4
        float m_fBargeSpeedReductionMax[6];              // 0x2EC
        float m_fGroundStrikeMinSpeed;                   // 0x304
        float m_fGroundStrikeMaxSpeed;                   // 0x308
        float m_fGroundStrikeMinForce;                   // 0x30C
        float m_fGroundStrikeMaxForce;                   // 0x310
        float m_fGroundStrikeMinForceRadius;             // 0x314
        float m_fGroundStrikeMaxForceRadius;             // 0x318
        float m_fGroundStrikeMinDamage;                  // 0x31C
        float m_fGroundStrikeMaxDamage;                  // 0x320
        float m_fGroundStrikeMinDamageRadius;            // 0x324
        float m_fGroundStrikeMaxDamageRadius;            // 0x328
        float m_fGroundStrikeAccelDownTweak;             // 0x32C
        float m_fRushAtkHigh_VelBoost;                   // 0x330
        float m_fRushAtkHigh_RunningTargetVelBoost;      // 0x334
        float m_fThrowVelocityIncrementMaxTime;          // 0x338
        float m_fThrowRandomAngle;                       // 0x33C
        float m_fThrowMinVelocity[6];                    // 0x340
        float m_fThrowMaxVelocity[6];                    // 0x358
        float m_fThrowMaxMass[6];                        // 0x370
        CHARACTER::tThrowSetupData m_aThrowSetupData[2]; // 0x388
        float m_fFullHealth;                             // 0x3B8
        float m_fHealthFraction;                         // 0x3BC
        float m_fLimboTime;                              // 0x3C0
        float m_fFireDamageModifier;                     // 0x3C4
        unsigned int m_nNumFramesDisabledDamageReactionPostStunned; // 0x3C8
        unsigned short m_nMinNumFlinchFrames;            // 0x3CC
        unsigned short m_nMaxNumFlinchFrames;            // 0x3CE
        unsigned short m_nMinNumFlinchDisabledFrames;    // 0x3D0
        unsigned short m_nMaxNumFlinchDisabledFrames;    // 0x3D2
        float m_fForceThreshhold;                        // 0x3D4
        float m_fMainFireArmFlinchThreshhold;            // 0x3D8
        float m_fHeadFireArmFlinchThreshhold;            // 0x3DC
        float m_fArmFireArmFlinchThreshhold;             // 0x3E0
        float m_fLegFireArmFlinchThreshhold;             // 0x3E4
        float m_fMainCollisionFlinchThreshhold;          // 0x3E8
        float m_fMainFireArmRagdollThreshhold;           // 0x3EC
        float m_fMainFightingRagdollThreshhold;          // 0x3F0
        float m_fMainCollisionRagdollThreshhold;         // 0x3F4
        float m_fMainFireArmDamageThreshhold;            // 0x3F8
        float m_fHeadFireArmDamageThreshhold;            // 0x3FC
        float m_fArmFireArmDamageThreshhold;             // 0x400
        float m_fLegFireArmDamageThreshhold;             // 0x404
        float m_fMainCollisionDamageThreshhold;          // 0x408
        float m_fRagdollCollisionDamageModifier;         // 0x40C
        // MSVC on the big-endian Xbox 360 allocates bitfields from the most significant bit, so each byte's flags are
        // declared in reverse of their bit order. CD2's code gives the bits: 0x410 = StandardAtkLow(0), RushAtkHigh(1),
        // RushAtkLow(2), DamageReactionWhileStunned(3), DisableArmShotsIfOnlyOneWeapon(4), DisableArmShots(5),
        // DisableMovementFlinch(6), DisableFlinch(7); 0x411 = AttackHighImpact(5), StompAtk(6), StandardAtkHigh(7).
        unsigned char m_bDisableFlinch : 1;              // 0x410 bit 7
        unsigned char m_bDisableMovementFlinch : 1;      // 0x410 bit 6
        unsigned char m_bDisableArmShots : 1;            // 0x410 bit 5
        unsigned char m_bDisableArmShotsIfOnlyOneWeapon : 1; // 0x410 bit 4
        unsigned char m_bDamageReactionWhileStunned : 1; // 0x410 bit 3
        unsigned char m_bRushAtkLow_HighImpact : 1;      // 0x410 bit 2
        unsigned char m_bRushAtkHigh_HighImpact : 1;     // 0x410 bit 1
        unsigned char m_bStandardAtkLow_HighImpact : 1;  // 0x410 bit 0
        unsigned char m_bStandardAtkHigh_HighImpact : 1; // 0x411 bit 7
        unsigned char m_bStompAtk_HighImpact : 1;        // 0x411 bit 6
        unsigned char m_bAttackHighImpact : 1;           // 0x411 bit 5
        // The five low bits of the second byte are not parsed by HandleAttributes; RuffKing's PDB lists no names.
        unsigned char : 5;                               // 0x411 bits 4..0

        CD2_LAYOUT_CHECKS(cStrengthSkillProfile,
            CD2_SIZE(cStrengthSkillProfile, 0x414)
            CD2_OFFSET(cStrengthSkillProfile, m_sProfileName, 0x7C)
            CD2_OFFSET(cStrengthSkillProfile, m_Msg_Return_Self, 0x98)
            CD2_OFFSET(cStrengthSkillProfile, m_fMaxLiftMass, 0xA0)
            CD2_OFFSET(cStrengthSkillProfile, m_fAttackForceMin, 0xC4)
            CD2_OFFSET(cStrengthSkillProfile, m_fAttackForceMax, 0x154)
            CD2_OFFSET(cStrengthSkillProfile, m_fAttackMass, 0x1E4)
            CD2_OFFSET(cStrengthSkillProfile, m_fBargeSpeedReductionMin, 0x2D4)
            CD2_OFFSET(cStrengthSkillProfile, m_fRushAtkHigh_VelBoost, 0x330)
            CD2_OFFSET(cStrengthSkillProfile, m_aThrowSetupData, 0x388)
            CD2_OFFSET(cStrengthSkillProfile, m_fFullHealth, 0x3B8)
            CD2_OFFSET(cStrengthSkillProfile, m_nMinNumFlinchFrames, 0x3CC)
            CD2_OFFSET(cStrengthSkillProfile, m_fRagdollCollisionDamageModifier, 0x40C))
    };
}

#endif
