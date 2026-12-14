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
        union
        {
            float f;
            unsigned int u;
        } value;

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
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMaxLiftMass = value.f;
                }
                break;
            case CMD_Max_Push_Mass:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMaxPushMass = value.f;
                }
                break;
            case CMD_Character_Interaction_Strength:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fCharacterInteractionStrength = value.f;
                }
                break;
            case CMD_LiftMassMultiForCarryEffectDownScaling:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fLiftMassMultiForCarryEffectDownScaling = value.f;
                }
                break;
            case CMD_UpperHand2HandDist:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fUpperHand2HandRadiusMul = value.f;
                }
                break;
            case CMD_AttackStrength:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackStrength = value.f;
                }
                break;
            case CMD_NPCPropAttackStrength:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fNPCPropAttackStrength = value.f;
                }
                break;
            case CMD_BargeAttackStrength:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeAttackStrength = value.f;
                }
                break;
            case CMD_AttackHighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bAttackHighImpact = value.u != 0;
                }
                break;
            case CMD_StompAtk_HighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bStompAtk_HighImpact = value.u != 0;
                }
                break;
            case CMD_StandardAtkHigh_HighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bStandardAtkHigh_HighImpact = value.u != 0;
                }
                break;
            case CMD_StandardAtkLow_HighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bStandardAtkLow_HighImpact = value.u != 0;
                }
                break;
            case CMD_RushAtkHigh_HighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bRushAtkHigh_HighImpact = value.u != 0;
                }
                break;
            case CMD_RushAtkHigh_VelBoost:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fRushAtkHigh_VelBoost = value.f;
                }
                break;
            case CMD_RushAtkHigh_RunningTargetVelBoost:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fRushAtkHigh_RunningTargetVelBoost = value.f;
                }
                break;
            case CMD_RushAtkLow_HighImpact:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bRushAtkLow_HighImpact = value.u != 0;
                }
                break;
            case CMD_StompAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][0] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][0] = value.f;
                }
                break;
            case CMD_StompAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][0] = value.f;
                }
                break;
            case CMD_StompAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][1] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][1] = value.f;
                }
                break;
            case CMD_StompAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][1] = value.f;
                }
                break;
            case CMD_StompAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][2] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][2] = value.f;
                }
                break;
            case CMD_StompAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][2] = value.f;
                }
                break;
            case CMD_StompAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][3] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][3] = value.f;
                }
                break;
            case CMD_StompAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][3] = value.f;
                }
                break;
            case CMD_StompAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][4] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][4] = value.f;
                }
                break;
            case CMD_StompAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][4] = value.f;
                }
                break;
            case CMD_StompAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[0][5] = value.f;
                }
                break;
            case CMD_StompAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[0][5] = value.f;
                }
                break;
            case CMD_StompAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[0][5] = value.f;
                }
                break;
            case CMD_StompAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[0] = value.f;
                }
                break;
            case CMD_StompAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[0] = value.f;
                }
                break;
            case CMD_StompAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[0] = value.f;
                }
                break;
            case CMD_StompAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[0] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][0] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][0] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][0] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][1] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][1] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][1] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][2] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][2] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][2] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][3] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][3] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][3] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][4] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][4] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][4] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[1][5] = value.f;
                }
                break;
            case CMD_StandLowAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[1][5] = value.f;
                }
                break;
            case CMD_StandLowAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[1][5] = value.f;
                }
                break;
            case CMD_StandLowAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[1] = value.f;
                }
                break;
            case CMD_StandLowAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[1] = value.f;
                }
                break;
            case CMD_StandLowAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[1] = value.f;
                }
                break;
            case CMD_StandLowAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[1] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][0] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][0] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][0] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][1] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][1] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][1] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][2] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][2] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][2] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][3] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][3] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][3] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][4] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][4] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][4] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[2][5] = value.f;
                }
                break;
            case CMD_StandHighAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[2][5] = value.f;
                }
                break;
            case CMD_StandHighAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[2][5] = value.f;
                }
                break;
            case CMD_StandHighAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[2] = value.f;
                }
                break;
            case CMD_StandHighAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[2] = value.f;
                }
                break;
            case CMD_StandHighAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[2] = value.f;
                }
                break;
            case CMD_StandHighAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[2] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][0] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][0] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][0] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][1] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][1] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][1] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][2] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][2] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][2] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][3] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][3] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][3] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][4] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][4] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][4] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[3][5] = value.f;
                }
                break;
            case CMD_RushLowAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[3][5] = value.f;
                }
                break;
            case CMD_RushLowAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[3][5] = value.f;
                }
                break;
            case CMD_RushLowAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[3] = value.f;
                }
                break;
            case CMD_RushLowAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[3] = value.f;
                }
                break;
            case CMD_RushLowAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[3] = value.f;
                }
                break;
            case CMD_RushLowAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[3] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][0] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][0] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][0] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][1] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][1] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][1] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][2] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][2] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][2] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][3] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][3] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][3] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][4] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][4] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][4] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[4][5] = value.f;
                }
                break;
            case CMD_RushHighAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[4][5] = value.f;
                }
                break;
            case CMD_RushHighAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[4][5] = value.f;
                }
                break;
            case CMD_RushHighAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[4] = value.f;
                }
                break;
            case CMD_RushHighAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[4] = value.f;
                }
                break;
            case CMD_RushHighAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[4] = value.f;
                }
                break;
            case CMD_RushHighAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[4] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][0] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][0] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[0] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[0] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][0] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][1] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][1] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[1] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[1] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][1] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][2] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][2] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[2] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[2] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][2] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][3] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][3] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[3] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[3] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][3] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][4] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][4] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[4] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[4] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][4] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMin[5][5] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackForceMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackForceMax[5][5] = value.f;
                }
                break;
            case CMD_ShoulderChargeSlowdownMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMin[5] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeSlowdownMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fBargeSpeedReductionMax[5] = value.f * fMPH_TO_METRES;
                }
                break;
            case CMD_ShoulderChargeAttackMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMass[5][5] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackMinVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinVerticalAngle[5] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackMaxVerticalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxVerticalAngle[5] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackMinHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMinHorazontalAngle[5] = value.f;
                }
                break;
            case CMD_ShoulderChargeAttackMaxHorazontalAngle:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fAttackMaxHorazontalAngle[5] = value.f;
                }
                break;
            case CMD_GroundStrikeMinSpeed:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMinSpeed = value.f;
                }
                break;
            case CMD_GroundStrikeMaxSpeed:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMaxSpeed = value.f;
                }
                break;
            case CMD_GroundStrikeMinForce:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMinForce = value.f;
                }
                break;
            case CMD_GroundStrikeMaxForce:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMaxForce = value.f;
                }
                break;
            case CMD_GroundStrikeMinForceRadius:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMinForceRadius = value.f;
                }
                break;
            case CMD_GroundStrikeMaxForceRadius:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMaxForceRadius = value.f;
                }
                break;
            case CMD_GroundStrikeMinDamage:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMinDamage = value.f;
                }
                break;
            case CMD_GroundStrikeMaxDamage:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMaxDamage = value.f;
                }
                break;
            case CMD_GroundStrikeMinDamageRadius:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMinDamageRadius = value.f;
                }
                break;
            case CMD_GroundStrikeMaxDamageRadius:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeMaxDamageRadius = value.f;
                }
                break;
            case CMD_GroundStrikeAccelDownTweak:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fGroundStrikeAccelDownTweak = value.f;
                }
                break;
            case CMD_ThrowMinArcHeight:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowMinArcHeight = value.f;
                }
                break;
            case CMD_ThrowMaxArcHeight:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowMaxArcHeight = value.f;
                }
                break;
            case CMD_ThrowStartDistArcInterpolation:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowMinArcInterpolationDistance = value.f;
                }
                break;
            case CMD_ThrowMaxDistance:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowMaxDistance = value.f;
                }
                break;
            case CMD_ThrowMinVelocity:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowMinVelocityHardLock = value.f;
                }
                break;
            case CMD_FreeAimVelocity:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[0].m_fThrowVelocityFreeAim = value.f;
                }
                break;
            case CMD_Grenade_ThrowMinArcHeight:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowMinArcHeight = value.f;
                }
                break;
            case CMD_Grenade_ThrowMaxArcHeight:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowMaxArcHeight = value.f;
                }
                break;
            case CMD_Grenade_ThrowStartDistArcInterpolation:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowMinArcInterpolationDistance = value.f;
                }
                break;
            case CMD_Grenade_ThrowMaxDistance:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowMaxDistance = value.f;
                }
                break;
            case CMD_Grenade_ThrowMinVelocity:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowMinVelocityHardLock = value.f;
                }
                break;
            case CMD_Grenade_FreeAimVelocity:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_aThrowSetupData[1].m_fThrowVelocityFreeAim = value.f;
                }
                break;
            case CMD_ThrowVelocityIncrementMaxTime:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowVelocityIncrementMaxTime = value.f;
                }
                break;
            case CMD_ThrowRandomRotation:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowRandomAngle = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[0] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[0] = value.f;
                }
                break;
            case CMD_ThrowMass_0:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[0] = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[1] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[1] = value.f;
                }
                break;
            case CMD_ThrowMass_1:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[1] = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[2] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[2] = value.f;
                }
                break;
            case CMD_ThrowMass_2:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[2] = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[3] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[3] = value.f;
                }
                break;
            case CMD_ThrowMass_3:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[3] = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[4] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[4] = value.f;
                }
                break;
            case CMD_ThrowMass_4:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[4] = value.f;
                }
                break;
            case CMD_ThrowVelocityMin_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMinVelocity[5] = value.f;
                }
                break;
            case CMD_ThrowVelocityMax_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxVelocity[5] = value.f;
                }
                break;
            case CMD_ThrowMass_5:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fThrowMaxMass[5] = value.f;
                }
                break;
            case CMD_MAX_HEALTH:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fFullHealth = value.f;
                }
                break;
            case CMD_CURRENT_HEALTH:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fHealthFraction = value.f;
                }
                break;
            case CMD_DEATH_LIMBO_TIME:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fLimboTime = value.f;
                }
                break;
            case CMD_FIREDAMAGE_MODIFIER:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fFireDamageModifier = value.f;
                }
                break;
            case CMD_MinNumFlinchFrames:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_nMinNumFlinchFrames = (unsigned short)value.u;
                }
                break;
            case CMD_MaxNumFlinchFrames:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_nMaxNumFlinchFrames = (unsigned short)value.u;
                }
                break;
            case CMD_MinNumFlinchDisabledFrames:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_nMinNumFlinchDisabledFrames = (unsigned short)value.u;
                }
                break;
            case CMD_MaxNumFlinchDisabledFrames:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_nMaxNumFlinchDisabledFrames = (unsigned short)value.u;
                }
                break;
            case CMD_DisableCharacterFlinch:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bDisableFlinch = value.u != 0;
                }
                break;
            case CMD_DisableMovementFlinch:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bDisableMovementFlinch = value.u != 0;
                }
                break;
            case CMD_DisableDamageReactionWhileStunned:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bDamageReactionWhileStunned = value.u != 0;
                }
                break;
            case CMD_NumFramesDisabledDamageReactionPostStunned:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_nNumFramesDisabledDamageReactionPostStunned = value.u;
                }
                break;
            case CMD_DisableArmShots:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bDisableArmShots = value.u != 0;
                }
                break;
            case CMD_DisableArmShotsIfOnlyOneWeapon:
                {
                    value.u = it->GetAs_UInt32();
                    RwMemNative32(&value.u, sizeof(value.u));
                    m_bDisableArmShotsIfOnlyOneWeapon = value.u != 0;
                }
                break;
            case CMD_ForceThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fForceThreshhold = value.f;
                }
                break;
            case CMD_MainFireArmFlinchThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainFireArmFlinchThreshhold = value.f;
                }
                break;
            case CMD_HeadFireArmFlinchThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fHeadFireArmFlinchThreshhold = value.f;
                }
                break;
            case CMD_ArmFireArmFlinchThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fArmFireArmFlinchThreshhold = value.f;
                }
                break;
            case CMD_LegFireArmFlinchThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fLegFireArmFlinchThreshhold = value.f;
                }
                break;
            case CMD_MainCollisionFlinchThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainCollisionFlinchThreshhold = value.f;
                }
                break;
            case CMD_MainFireArmRagdollThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainFireArmRagdollThreshhold = value.f;
                }
                break;
            case CMD_MainFightingRagdollThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainFightingRagdollThreshhold = value.f;
                }
                break;
            case CMD_MainCollisionRagdollThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainCollisionRagdollThreshhold = value.f;
                }
                break;
            case CMD_MainFireArmDamageThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainFireArmDamageThreshhold = value.f;
                }
                break;
            case CMD_HeadFireArmDamageThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fHeadFireArmDamageThreshhold = value.f;
                }
                break;
            case CMD_ArmFireArmDamageThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fArmFireArmDamageThreshhold = value.f;
                }
                break;
            case CMD_LegFireArmDamageThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fLegFireArmDamageThreshhold = value.f;
                }
                break;
            case CMD_MainCollisionDamageThreshhold:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fMainCollisionDamageThreshhold = value.f;
                }
                break;
            case CMD_RagdollCollisionDamageModifier:
                {
                    value.f = it->GetAs_float();
                    RwMemNative32(&value.f, sizeof(value.f));
                    m_fRagdollCollisionDamageModifier = value.f;
                }
                break;
            }
        }
    }
}
