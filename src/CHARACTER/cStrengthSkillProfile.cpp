// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "fun_runtime/retval.h"
#include "CHARACTER/cStrengthSkillProfile.h"
#include "rws/classfactory.h"

namespace CHARACTER
{
    const char *cStrengthSkillProfile::RetClassName() const
    {
        return "cStrengthSkillProfile";
    }

    static RWS::CClassFactory::CRegistrar cStrengthSkillProfileRegistrar(
        "cStrengthSkillProfile", cStrengthSkillProfile::MakeNew, 0x414, false);

    Fun_Runtime::RetVal cStrengthSkillProfile::Term()
    {
        return Ret_OK;
    }

    void cStrengthSkillProfile::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        for (RWS::CAttributeCommandIterator it(packet, "cStrengthSkillProfile"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Msg_Return_Self:
                {
                    Fun_Runtime::cString profileName(it->GetAs_char_ptr());
                    m_sProfileName = profileName;
                }
                ReplaceLinkedMsg(m_Msg_Return_Self, it->GetAs_char_ptr(), "return cStrengthSkillProfile*");
                break;
            case CMD_Max_Lift_Mass:
                m_fMaxLiftMass = it->GetAs_Real();
                break;
            case CMD_Max_Push_Mass:
                m_fMaxPushMass = it->GetAs_Real();
                break;
            case CMD_Character_Interaction_Strength:
                m_fCharacterInteractionStrength = it->GetAs_Real();
                break;
            case CMD_LiftMassMultiForCarryEffectDownScaling:
                m_fLiftMassMultiForCarryEffectDownScaling = it->GetAs_Real();
                break;
            case CMD_UpperHand2HandDist:
                m_fUpperHand2HandRadiusMul = it->GetAs_Real();
                break;
            case CMD_AttackStrength:
                m_fAttackStrength = it->GetAs_Real();
                break;
            case CMD_NPCPropAttackStrength:
                m_fNPCPropAttackStrength = it->GetAs_Real();
                break;
            case CMD_BargeAttackStrength:
                m_fBargeAttackStrength = it->GetAs_Real();
                break;
            case CMD_AttackHighImpact:
                m_bAttackHighImpact = it->GetAs_bool();
                break;
            case CMD_StompAtk_HighImpact:
                m_bStompAtk_HighImpact = it->GetAs_bool();
                break;
            case CMD_StandardAtkHigh_HighImpact:
                m_bStandardAtkHigh_HighImpact = it->GetAs_bool();
                break;
            case CMD_StandardAtkLow_HighImpact:
                m_bStandardAtkLow_HighImpact = it->GetAs_bool();
                break;
            case CMD_RushAtkHigh_HighImpact:
                m_bRushAtkHigh_HighImpact = it->GetAs_bool();
                break;
            case CMD_RushAtkHigh_VelBoost:
                m_fRushAtkHigh_VelBoost = it->GetAs_Real();
                break;
            case CMD_RushAtkHigh_RunningTargetVelBoost:
                m_fRushAtkHigh_RunningTargetVelBoost = it->GetAs_Real();
                break;
            case CMD_RushAtkLow_HighImpact:
                m_bRushAtkLow_HighImpact = it->GetAs_bool();
                break;
            case CMD_StompAttackForceMin_0:
                m_fAttackForceMin[0][0] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_0:
                m_fAttackForceMax[0][0] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_0:
                m_fAttackMass[0][0] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMin_1:
                m_fAttackForceMin[0][1] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_1:
                m_fAttackForceMax[0][1] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_1:
                m_fAttackMass[0][1] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMin_2:
                m_fAttackForceMin[0][2] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_2:
                m_fAttackForceMax[0][2] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_2:
                m_fAttackMass[0][2] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMin_3:
                m_fAttackForceMin[0][3] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_3:
                m_fAttackForceMax[0][3] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_3:
                m_fAttackMass[0][3] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMin_4:
                m_fAttackForceMin[0][4] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_4:
                m_fAttackForceMax[0][4] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_4:
                m_fAttackMass[0][4] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMin_5:
                m_fAttackForceMin[0][5] = it->GetAs_Real();
                break;
            case CMD_StompAttackForceMax_5:
                m_fAttackForceMax[0][5] = it->GetAs_Real();
                break;
            case CMD_StompAttackMass_5:
                m_fAttackMass[0][5] = it->GetAs_Real();
                break;
            case CMD_StompAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[0] = it->GetAs_Real();
                break;
            case CMD_StompAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[0] = it->GetAs_Real();
                break;
            case CMD_StompAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[0] = it->GetAs_Real();
                break;
            case CMD_StompAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[0] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_0:
                m_fAttackForceMin[1][0] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_0:
                m_fAttackForceMax[1][0] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_0:
                m_fAttackMass[1][0] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_1:
                m_fAttackForceMin[1][1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_1:
                m_fAttackForceMax[1][1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_1:
                m_fAttackMass[1][1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_2:
                m_fAttackForceMin[1][2] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_2:
                m_fAttackForceMax[1][2] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_2:
                m_fAttackMass[1][2] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_3:
                m_fAttackForceMin[1][3] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_3:
                m_fAttackForceMax[1][3] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_3:
                m_fAttackMass[1][3] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_4:
                m_fAttackForceMin[1][4] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_4:
                m_fAttackForceMax[1][4] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_4:
                m_fAttackMass[1][4] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMin_5:
                m_fAttackForceMin[1][5] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackForceMax_5:
                m_fAttackForceMax[1][5] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMass_5:
                m_fAttackMass[1][5] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[1] = it->GetAs_Real();
                break;
            case CMD_StandLowAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[1] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_0:
                m_fAttackForceMin[2][0] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_0:
                m_fAttackForceMax[2][0] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_0:
                m_fAttackMass[2][0] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_1:
                m_fAttackForceMin[2][1] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_1:
                m_fAttackForceMax[2][1] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_1:
                m_fAttackMass[2][1] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_2:
                m_fAttackForceMin[2][2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_2:
                m_fAttackForceMax[2][2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_2:
                m_fAttackMass[2][2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_3:
                m_fAttackForceMin[2][3] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_3:
                m_fAttackForceMax[2][3] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_3:
                m_fAttackMass[2][3] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_4:
                m_fAttackForceMin[2][4] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_4:
                m_fAttackForceMax[2][4] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_4:
                m_fAttackMass[2][4] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMin_5:
                m_fAttackForceMin[2][5] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackForceMax_5:
                m_fAttackForceMax[2][5] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMass_5:
                m_fAttackMass[2][5] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[2] = it->GetAs_Real();
                break;
            case CMD_StandHighAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[2] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_0:
                m_fAttackForceMin[3][0] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_0:
                m_fAttackForceMax[3][0] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_0:
                m_fAttackMass[3][0] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_1:
                m_fAttackForceMin[3][1] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_1:
                m_fAttackForceMax[3][1] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_1:
                m_fAttackMass[3][1] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_2:
                m_fAttackForceMin[3][2] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_2:
                m_fAttackForceMax[3][2] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_2:
                m_fAttackMass[3][2] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_3:
                m_fAttackForceMin[3][3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_3:
                m_fAttackForceMax[3][3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_3:
                m_fAttackMass[3][3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_4:
                m_fAttackForceMin[3][4] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_4:
                m_fAttackForceMax[3][4] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_4:
                m_fAttackMass[3][4] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMin_5:
                m_fAttackForceMin[3][5] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackForceMax_5:
                m_fAttackForceMax[3][5] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMass_5:
                m_fAttackMass[3][5] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[3] = it->GetAs_Real();
                break;
            case CMD_RushLowAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[3] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_0:
                m_fAttackForceMin[4][0] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_0:
                m_fAttackForceMax[4][0] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_0:
                m_fAttackMass[4][0] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_1:
                m_fAttackForceMin[4][1] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_1:
                m_fAttackForceMax[4][1] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_1:
                m_fAttackMass[4][1] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_2:
                m_fAttackForceMin[4][2] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_2:
                m_fAttackForceMax[4][2] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_2:
                m_fAttackMass[4][2] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_3:
                m_fAttackForceMin[4][3] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_3:
                m_fAttackForceMax[4][3] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_3:
                m_fAttackMass[4][3] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_4:
                m_fAttackForceMin[4][4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_4:
                m_fAttackForceMax[4][4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_4:
                m_fAttackMass[4][4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMin_5:
                m_fAttackForceMin[4][5] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackForceMax_5:
                m_fAttackForceMax[4][5] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMass_5:
                m_fAttackMass[4][5] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[4] = it->GetAs_Real();
                break;
            case CMD_RushHighAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[4] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_0:
                m_fAttackForceMin[5][0] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_0:
                m_fAttackForceMax[5][0] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_0:
                m_fBargeSpeedReductionMin[0] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_0:
                m_fBargeSpeedReductionMax[0] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_0:
                m_fAttackMass[5][0] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_1:
                m_fAttackForceMin[5][1] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_1:
                m_fAttackForceMax[5][1] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_1:
                m_fBargeSpeedReductionMin[1] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_1:
                m_fBargeSpeedReductionMax[1] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_1:
                m_fAttackMass[5][1] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_2:
                m_fAttackForceMin[5][2] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_2:
                m_fAttackForceMax[5][2] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_2:
                m_fBargeSpeedReductionMin[2] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_2:
                m_fBargeSpeedReductionMax[2] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_2:
                m_fAttackMass[5][2] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_3:
                m_fAttackForceMin[5][3] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_3:
                m_fAttackForceMax[5][3] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_3:
                m_fBargeSpeedReductionMin[3] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_3:
                m_fBargeSpeedReductionMax[3] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_3:
                m_fAttackMass[5][3] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_4:
                m_fAttackForceMin[5][4] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_4:
                m_fAttackForceMax[5][4] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_4:
                m_fBargeSpeedReductionMin[4] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_4:
                m_fBargeSpeedReductionMax[4] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_4:
                m_fAttackMass[5][4] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMin_5:
                m_fAttackForceMin[5][5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackForceMax_5:
                m_fAttackForceMax[5][5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeSlowdownMin_5:
                m_fBargeSpeedReductionMin[5] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeSlowdownMax_5:
                m_fBargeSpeedReductionMax[5] = it->GetAs_Real() * fMPH_TO_METRES;
                break;
            case CMD_ShoulderChargeAttackMass_5:
                m_fAttackMass[5][5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackMinVerticalAngle:
                m_fAttackMinVerticalAngle[5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackMaxVerticalAngle:
                m_fAttackMaxVerticalAngle[5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackMinHorazontalAngle:
                m_fAttackMinHorazontalAngle[5] = it->GetAs_Real();
                break;
            case CMD_ShoulderChargeAttackMaxHorazontalAngle:
                m_fAttackMaxHorazontalAngle[5] = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMinSpeed:
                m_fGroundStrikeMinSpeed = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMaxSpeed:
                m_fGroundStrikeMaxSpeed = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMinForce:
                m_fGroundStrikeMinForce = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMaxForce:
                m_fGroundStrikeMaxForce = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMinForceRadius:
                m_fGroundStrikeMinForceRadius = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMaxForceRadius:
                m_fGroundStrikeMaxForceRadius = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMinDamage:
                m_fGroundStrikeMinDamage = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMaxDamage:
                m_fGroundStrikeMaxDamage = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMinDamageRadius:
                m_fGroundStrikeMinDamageRadius = it->GetAs_Real();
                break;
            case CMD_GroundStrikeMaxDamageRadius:
                m_fGroundStrikeMaxDamageRadius = it->GetAs_Real();
                break;
            case CMD_GroundStrikeAccelDownTweak:
                m_fGroundStrikeAccelDownTweak = it->GetAs_Real();
                break;
            case CMD_ThrowMinArcHeight:
                m_aThrowSetupData[0].m_fThrowMinArcHeight = it->GetAs_Real();
                break;
            case CMD_ThrowMaxArcHeight:
                m_aThrowSetupData[0].m_fThrowMaxArcHeight = it->GetAs_Real();
                break;
            case CMD_ThrowStartDistArcInterpolation:
                m_aThrowSetupData[0].m_fThrowMinArcInterpolationDistance = it->GetAs_Real();
                break;
            case CMD_ThrowMaxDistance:
                m_aThrowSetupData[0].m_fThrowMaxDistance = it->GetAs_Real();
                break;
            case CMD_ThrowMinVelocity:
                m_aThrowSetupData[0].m_fThrowMinVelocityHardLock = it->GetAs_Real();
                break;
            case CMD_FreeAimVelocity:
                m_aThrowSetupData[0].m_fThrowVelocityFreeAim = it->GetAs_Real();
                break;
            case CMD_Grenade_ThrowMinArcHeight:
                m_aThrowSetupData[1].m_fThrowMinArcHeight = it->GetAs_Real();
                break;
            case CMD_Grenade_ThrowMaxArcHeight:
                m_aThrowSetupData[1].m_fThrowMaxArcHeight = it->GetAs_Real();
                break;
            case CMD_Grenade_ThrowStartDistArcInterpolation:
                m_aThrowSetupData[1].m_fThrowMinArcInterpolationDistance = it->GetAs_Real();
                break;
            case CMD_Grenade_ThrowMaxDistance:
                m_aThrowSetupData[1].m_fThrowMaxDistance = it->GetAs_Real();
                break;
            case CMD_Grenade_ThrowMinVelocity:
                m_aThrowSetupData[1].m_fThrowMinVelocityHardLock = it->GetAs_Real();
                break;
            case CMD_Grenade_FreeAimVelocity:
                m_aThrowSetupData[1].m_fThrowVelocityFreeAim = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityIncrementMaxTime:
                m_fThrowVelocityIncrementMaxTime = it->GetAs_Real();
                break;
            case CMD_ThrowRandomRotation:
                m_fThrowRandomAngle = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_0:
                m_fThrowMinVelocity[0] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_0:
                m_fThrowMaxVelocity[0] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_0:
                m_fThrowMaxMass[0] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_1:
                m_fThrowMinVelocity[1] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_1:
                m_fThrowMaxVelocity[1] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_1:
                m_fThrowMaxMass[1] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_2:
                m_fThrowMinVelocity[2] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_2:
                m_fThrowMaxVelocity[2] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_2:
                m_fThrowMaxMass[2] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_3:
                m_fThrowMinVelocity[3] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_3:
                m_fThrowMaxVelocity[3] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_3:
                m_fThrowMaxMass[3] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_4:
                m_fThrowMinVelocity[4] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_4:
                m_fThrowMaxVelocity[4] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_4:
                m_fThrowMaxMass[4] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMin_5:
                m_fThrowMinVelocity[5] = it->GetAs_Real();
                break;
            case CMD_ThrowVelocityMax_5:
                m_fThrowMaxVelocity[5] = it->GetAs_Real();
                break;
            case CMD_ThrowMass_5:
                m_fThrowMaxMass[5] = it->GetAs_Real();
                break;
            case CMD_MAX_HEALTH:
                m_fFullHealth = it->GetAs_Real();
                break;
            case CMD_CURRENT_HEALTH:
                m_fHealthFraction = it->GetAs_Real();
                break;
            case CMD_DEATH_LIMBO_TIME:
                m_fLimboTime = it->GetAs_Real();
                break;
            case CMD_FIREDAMAGE_MODIFIER:
                m_fFireDamageModifier = it->GetAs_Real();
                break;
            case CMD_MinNumFlinchFrames:
                m_nMinNumFlinchFrames = (unsigned short)it->GetAs_Int32();
                break;
            case CMD_MaxNumFlinchFrames:
                m_nMaxNumFlinchFrames = (unsigned short)it->GetAs_Int32();
                break;
            case CMD_MinNumFlinchDisabledFrames:
                m_nMinNumFlinchDisabledFrames = (unsigned short)it->GetAs_Int32();
                break;
            case CMD_MaxNumFlinchDisabledFrames:
                m_nMaxNumFlinchDisabledFrames = (unsigned short)it->GetAs_Int32();
                break;
            case CMD_DisableCharacterFlinch:
                m_bDisableFlinch = it->GetAs_bool();
                break;
            case CMD_DisableMovementFlinch:
                m_bDisableMovementFlinch = it->GetAs_bool();
                break;
            case CMD_DisableDamageReactionWhileStunned:
                m_bDamageReactionWhileStunned = it->GetAs_bool();
                break;
            case CMD_NumFramesDisabledDamageReactionPostStunned:
                m_nNumFramesDisabledDamageReactionPostStunned = it->GetAs_Int32();
                break;
            case CMD_DisableArmShots:
                m_bDisableArmShots = it->GetAs_bool();
                break;
            case CMD_DisableArmShotsIfOnlyOneWeapon:
                m_bDisableArmShotsIfOnlyOneWeapon = it->GetAs_bool();
                break;
            case CMD_ForceThreshhold:
                m_fForceThreshhold = it->GetAs_Real();
                break;
            case CMD_MainFireArmFlinchThreshhold:
                m_fMainFireArmFlinchThreshhold = it->GetAs_Real();
                break;
            case CMD_HeadFireArmFlinchThreshhold:
                m_fHeadFireArmFlinchThreshhold = it->GetAs_Real();
                break;
            case CMD_ArmFireArmFlinchThreshhold:
                m_fArmFireArmFlinchThreshhold = it->GetAs_Real();
                break;
            case CMD_LegFireArmFlinchThreshhold:
                m_fLegFireArmFlinchThreshhold = it->GetAs_Real();
                break;
            case CMD_MainCollisionFlinchThreshhold:
                m_fMainCollisionFlinchThreshhold = it->GetAs_Real();
                break;
            case CMD_MainFireArmRagdollThreshhold:
                m_fMainFireArmRagdollThreshhold = it->GetAs_Real();
                break;
            case CMD_MainFightingRagdollThreshhold:
                m_fMainFightingRagdollThreshhold = it->GetAs_Real();
                break;
            case CMD_MainCollisionRagdollThreshhold:
                m_fMainCollisionRagdollThreshhold = it->GetAs_Real();
                break;
            case CMD_MainFireArmDamageThreshhold:
                m_fMainFireArmDamageThreshhold = it->GetAs_Real();
                break;
            case CMD_HeadFireArmDamageThreshhold:
                m_fHeadFireArmDamageThreshhold = it->GetAs_Real();
                break;
            case CMD_ArmFireArmDamageThreshhold:
                m_fArmFireArmDamageThreshhold = it->GetAs_Real();
                break;
            case CMD_LegFireArmDamageThreshhold:
                m_fLegFireArmDamageThreshhold = it->GetAs_Real();
                break;
            case CMD_MainCollisionDamageThreshhold:
                m_fMainCollisionDamageThreshhold = it->GetAs_Real();
                break;
            case CMD_RagdollCollisionDamageModifier:
                m_fRagdollCollisionDamageModifier = it->GetAs_Real();
                break;
            }
        }
    }
}
