// VFX/cBeaconExplosionEffect.cpp: RuffKing's Libraries/Shared/VFX/cBeaconExplosionEffect.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"

#include "VFX/cPostProcessEffect.h"
#include "VFX/cBeaconExplosionEffect.h"
#include "VFX/cPostProcess.h"
#include "VFX/cBeaconExplosionShaders.h"

#include "cd2/memory.h"

namespace VFX
{
    cShader *cBeaconExplosionEffect::ms_pPassThroughAlpha;

    void cBeaconExplosionEffect::Create()
    {
        if (!ms_pPassThroughAlpha)
            ms_pPassThroughAlpha = new cShader_PassThroughAlpha;
    }

    // CD2 0x828050C8: slot 9 of the beacon-explosion tables (0x82155374/0x8215539C).
    void cPostProcessEffect::SetRemoveWhenDone(int const bDelete)
    {
        m_bRemoveWhenDone = bDelete;
    }

    // CD2 0x828052B8: slot 1 of table 0x8215539C.
    int cBeaconExplosionEffect::Initialize()
    {
        SetRemoveWhenDone(1);
        m_dwSavedSlot = cPostProcess::GetInstance()->GetActiveSlot();
        SetEnabled(1);
        return 1;
    }

    // CD2 0x82805320: slot 3 of table 0x8215539C.
    void cBeaconExplosionEffect::OnRemove()
    {
        SetEnabled(0);
        cPostProcess::GetInstance()->SetActiveSlot(m_dwSavedSlot);
    }
}
