// GangManager/cGangManager.cpp: RuffKing's Libraries/Shared/GangManager/cGangManager.cpp.
// The opening descriptor factory belongs to cGangInfo; CD2's split places it in this object.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "GangManager/cGangInfo.h"
#include "GangManager/cGangManager.h"
#include "cd2/memory.h"

namespace GangManager
{
    Fun_Runtime::cClass &cGangInfo::StaticCreateClass()
    {
        static Fun_Runtime::cClass *descriptor = new Fun_Runtime::cClass(0x40D, "cGangInfo", 0x1764);
        return *descriptor;
    }

    cGangInfo::cGangInfo(unsigned int nID) : m_nID(nID), m_bUseEnforcerLevelZero(false), m_pParentFaction(NULL)
    {
        ClearPopData();
        m_bUseNightData = false;
        m_bUseNightTrafficScalars = false;
        m_bDaytime = true;
        m_nCurrentNightScalar = 2;
        m_fBeaconNightTrafficScalars[0] = 1.0f;
        m_fBeaconNightTrafficScalars[1] = 0.5f;
        m_fBeaconNightTrafficScalars[2] = 0.0f;
    }

    const Fun_Runtime::cClass &cGangManager::RetClass() const
    {
        return *ms_pcGangManagerClass;
    }

    bool cGangManager::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcGangManagerClass->IsA(c);
    }

    Fun_Runtime::cClass &cGangManager::StaticCreateClass()
    {
        static Fun_Runtime::cClass *gangManagerClass = new Fun_Runtime::cClass(0x40C, "cGangManager", 0x50);
        return *gangManagerClass;
    }
}
