// PHYSICS/LaunchPad/cLaunchPad.cpp: RuffKing's Libraries/Shared/Physics/LaunchPad/cLaunchPad.cpp. Only the constructor,
// which cPortableLaunchPad's needs in its link, is written yet.
#include "PHYSICS/cLaunchPad.h"
#include "PHYSICS/cBody.h"
#include "fun_runtime/oldvec3.h"

namespace PHYSICS
{
    // CD2 0x8232C168.
    cLaunchPad::cLaunchPad()
        : m_vLaunchPos(Fun_Runtime::ZeroVec), m_vTargetPos(Fun_Runtime::ZeroVec), m_fHeight(10.0f), m_pIgnore(0),
          m_pVFXLaunch(0), m_pVFXTarget(0), m_pVFXTrail(0), m_pPhantom(0), m_fTrailEndTime(0.0f),
          m_fPadDrawDistanceCampaign(150.0f), m_fPadDrawDistancePVP(1500.0f), m_fPadFadeOutTime(2.0f), m_fPadFadeInTime(1.0f),
          bStallingBeforeRestart(false), m_bFlag191(false)
    {
    }
}
