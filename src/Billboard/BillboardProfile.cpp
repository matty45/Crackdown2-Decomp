// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "Billboard/BillboardProfile.h"

namespace Billboard
{
    inline BillboardProfile::BillboardProfile() : m_nNumBulletinPlays(0), m_nNumPSAPlays(0)
    {
        m_vBeaconNumberVideos.reserve(9);
        m_vAgentAppreciationVideos.reserve(9);
        XMemSet(m_pAgentAppreciationStrengthLevel, 0, sizeof(m_pAgentAppreciationStrengthLevel));
        g_pBillboardProfile = this;
    }

    RWS::CAttributeHandler *BillboardProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new BillboardProfile;
    }

    const char *BillboardProfile::RetClassName() const
    {
        return "BillboardProfile";
    }

    BillboardProfile::~BillboardProfile()
    {
        g_pBillboardProfile = NULL;
    }

    static RWS::CClassFactory::CRegistrar BillboardProfileRegistrar(
        "BillboardProfile", BillboardProfile::MakeNew, 0x64, false);
}
