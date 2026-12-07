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
#include "VFX/cBeaconExplosionState.h"
#include "VFX/cBeaconExplosionPassThroughShader.h"

// CD2 0x827DB630: returns the beacon-explosion singleton (0x838012E0); its name is ours.
VFX::cBeaconExplosionState *Ext_827DB630();

namespace VFX
{
    // CD2 0x828050C8: slot 9 of the beacon-explosion tables (0x82155374/0x8215539C).
    void cPostProcessEffect::SetRemoveWhenDone(int const bDelete)
    {
        m_bRemoveWhenDone = bDelete;
    }

    cBeaconExplosionPassThroughShader *cBeaconExplosionPassThroughShader::ms_pInstance;

    bool cBeaconExplosionPassThroughShader::ReloadInstance(bool revert)
    {
        if (ms_pInstance)
        {
            ms_pInstance->Reload(revert);
            cBeaconExplosionPassThroughShader *shader = ms_pInstance;
            Ext_82B8A7B0(shader->m_pVertexShader);
            Ext_82B8A780(shader->m_pPixelShader);
        }
        return true;
    }

    cShader::ReloadCallback cBeaconExplosionPassThroughShader::GetReloadCallback() const
    {
        return ReloadInstance;
    }

    // CD2 0x828052B8: slot 1 of table 0x8215539C.
    int cBeaconExplosionEffect::Initialize()
    {
        SetRemoveWhenDone(1);
        m_dwSavedSlot = Ext_827DB630()->m_nSavedSlotIndex;
        SetEnabled(1);
        return 1;
    }

    // CD2 0x82805320: slot 3 of table 0x8215539C.
    void cBeaconExplosionEffect::OnRemove()
    {
        SetEnabled(0);
        unsigned long savedSlot = m_dwSavedSlot;
        cBeaconExplosionState *pState = Ext_827DB630();
        if (savedSlot <= 4)
        {
            pState->m_nSavedSlotIndex = savedSlot;
            pState->m_nSavedSlotMode = 1;
        }
    }
}
