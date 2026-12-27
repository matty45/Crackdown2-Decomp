// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterGlobalDlcProfile.h"
#include "rws/classfactory.h"

namespace CHARACTER
{
    inline cCharacterGlobalDlcProfile::cCharacterGlobalDlcProfile()
    {
        g_pCharGlobalDlcProfile = this;
        SetDefaults();
    }

    inline cCharacterGlobalDlcProfile::~cCharacterGlobalDlcProfile()
    {
        g_pCharGlobalDlcProfile = 0;
    }

    inline void cCharacterGlobalDlcProfile::SetDefaults()
    {
        m_fKickDistance = 40.0f;
        m_fThrowDistance = 40.0f;
        m_fSuperSwimTopSpeed = 125.0f * fMPH_TO_METRES;
        m_fSuperSwimAccelPerSec = 20.0f;
        m_fSuperSpeedTopSpeed = 125.0f * fMPH_TO_METRES;
        m_fSuperSpeedAccelPerSec = 20.0f;
        m_fSuperSpeedMaxFOVIncrease = 30.0f;
        m_fSuperSpeedMaxFovIncresePerSecond = 10.0f;
        m_fSuperSpeedMaxFovDecreasePerSecond = 10.0f;
        m_fSuperSpeedTimeToDefaultFOV = 1.5f;
        m_fSuperSpeedTimeToDefaultFOVStopped = 0.3f;
        m_fJumpLargeHeight = 16.0f;
        m_fJumpFallDistanceToDeath = 150.0f;
        m_pRocketProto = 0;
    }

    RWS::CAttributeHandler *cCharacterGlobalDlcProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cCharacterGlobalDlcProfile;
    }

    const char *cCharacterGlobalDlcProfile::RetClassName() const
    {
        return "cCharacterGlobalDlcProfile";
    }

    static RWS::CClassFactory::CRegistrar cCharacterGlobalDlcProfileRegistrar(
        "cCharacterGlobalDlcProfile", cCharacterGlobalDlcProfile::MakeNew, 0xA8, false);
}
