// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "ORB/cSkillPickupProfile.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"

namespace ORB
{
    cSkillPickupProfile *cSkillPickupProfile::ms_pSingleton;

    const char *cSkillPickupProfile::RetClassName() const
    {
        return "cSkillPickupProfile";
    }

    static RWS::CClassFactory::CRegistrar cSkillPickupProfileRegistrar(
        "cSkillPickupProfile", cSkillPickupProfile::MakeNew, 0xB0, false);

    // CD2 0x82756D18: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cSkillPickupProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cSkillPickupProfile;
    }

    cSkillPickupProfile::cSkillPickupProfile()
        : m_fCollectedRadSq(0.5625f), m_fCollectionAcceleration(10.0f), m_fMinDropDistance(1.0f), m_fMaxDropDistance(3.0f),
          m_fTimeToDestinationPerMeter(0.75f), m_fOneOverK(1.3333334f), m_vecKGOver2(0.0f, -3.67875f, 0.0f),
          m_vecGravity(0.0f, -9.81f, 0.0f), m_nAbsorbEffectId(-1), m_nSkinGlowEffectId(-1), m_nSkinGlowFadeDuration(500),
          m_fEffectScale(0.6f)
    {
        ms_pSingleton = this;
        tSkillPickupData *pData = m_aSkillPickupData;
        for (tSkillPickupData *const pEnd = pData + 5; pData != pEnd; ++pData)
        {
            pData->nMaxPickups = 128;
            pData->nEffectID = -1;
        }
        m_aSkillPickupData[0].nSkill = RPG::eSk_Athletics;
        m_aSkillPickupData[1].nSkill = RPG::eSk_Driving;
        m_aSkillPickupData[2].nSkill = RPG::eSk_Explosives;
        m_aSkillPickupData[3].nSkill = RPG::eSk_Fighting;
        m_aSkillPickupData[4].nSkill = RPG::eSk_FireArms;
    }

    inline cSkillPickupProfile::~cSkillPickupProfile()
    {
        ms_pSingleton = 0;
    }
}
