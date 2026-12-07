// PHYSICS/cPickup.cpp: RuffKing's Libraries/Shared/Physics/cPickup.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "PHYSICS/cPickupBase.h"
#include "PHYSICS/cPickup.h"
#include "cd2/memory.h"
#include "PHYSICS/cDynamicPickup.h"
#include "PHYSICS/cPickupManager.h"
#include "VFX/cParticleEffectInstance.h"
#include "fun_runtime/mtx.h"

namespace PHYSICS
{
    // CD2 initializer 0x82FF0698 stores the descriptor used by RetClass at 0x83849530.
    const Fun_Runtime::cClass *cPickup::ms_pcPickupClass = &cPickup::StaticCreateClass();

    RWS::CAttributeHandler *cPickupBase::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cPickupBase;
    }

    const char *cPickupBase::RetClassName() const
    {
        return "cPickupBase";
    }

    Fun_Runtime::Vec3 cPickupBase::RetScriptPosition() const
    {
        return Fun_Runtime::Vec3(m_Position.x, m_Position.y, m_Position.z);
    }

    const Fun_Runtime::cClass &cPickup::RetClass() const
    {
        return *ms_pcPickupClass;
    }

    bool cPickup::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcPickupClass->IsA(c);
    }

    const char *cPickup::RetClassName() const
    {
        return "cPickup";
    }

    const Fun_Runtime::cClass &cDynamicPickup::RetClass() const
    {
        return *ms_pcDynamicPickupClass;
    }

    bool cDynamicPickup::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcDynamicPickupClass->IsA(c);
    }

    bool cDynamicPickup::CanPickupNow()
    {
        return m_fCantPickupTimer <= 0.0f;
    }

    bool cDynamicPickup::IsOwnedLocally()
    {
        return m_eNetRole == eNR_Authority;
    }

    void cDynamicPickup::CalculateLOD(int nNodeID)
    {
        m_LOD[nNodeID] = 0;
    }

    Fun_Runtime::cClass &cPickupBase::StaticCreateClass()
    {
        static Fun_Runtime::cClass *pickupBaseClass = new Fun_Runtime::cClass(0x113, "cPickupBase", 0x150);
        return *pickupBaseClass;
    }

    cPickupBase::~cPickupBase()
    {
    }

    // CD2 0x8270A460 (RuffKing's shape: store the position, then move the pickup's effect to it).
    void cPickupBase::SetPosition(Fun_Runtime::Vec3 const &Pos)
    {
        m_Position = Pos;
        VFX::cParticleEffectInstance *pVFX = m_pPickUpVFX;
        if (pVFX)
        {
            Fun_Runtime::Mtx mat(pVFX->GetMatrix());
            mat.SetPos(m_Position);
            pVFX->SetMatrix(&mat);
        }
    }

    // CD2 0x8270A570: cPickupBase is constructed out of line and the compiler then installs cPickup's tables.
    cPickup::cPickup()
    {
    }

    Fun_Runtime::cClass &cPickup::StaticCreateClass()
    {
        static Fun_Runtime::cClass *pickupClass = new Fun_Runtime::cClass(0x114, "cPickup", 0x150);
        return *pickupClass;
    }

    Fun_Runtime::cClass &cDynamicPickup::StaticCreateClass()
    {
        static Fun_Runtime::cClass *dynamicPickupClass = new Fun_Runtime::cClass(0x118, "cDynamicPickup", 0x3B0);
        return *dynamicPickupClass;
    }

    // WIP: CD2 0x8270ADE8 also destroys the replication object at +0x150 before ~cPickupBase.
    cDynamicPickup::~cDynamicPickup()
    {
    }

    void cDynamicPickup::ReplicateHeaderData()
    {
        Fun_Runtime::Vec3 v(m_Position.x, m_Position.y, m_Position.z);
        v.w = 0.0f;
        cReplicatedClass::m_BitStream.WriteXMVECTOR3(v.v);
        cReplicatedClass::m_BitStream.WriteUInt32(GetOwnerShipTimeStamp());
    }

    void cDynamicPickup::ReplicateInitialFields()
    {
        SetFieldStateForCurrentNode(sReplicatedField::WriteSkipOnce, eRP_Position);
        Fun_Runtime::Vec3 v(m_Position.x, m_Position.y, m_Position.z);
        v.w = 0.0f;
        _AllocateXMVECTOR3(v.v, eRP_Position, sReplicatedField::WriteReliable);
        _AllocateUInt8(m_nPickupState, eRP_PickupState, sReplicatedField::WriteReliable);
        m_ForceReliableThisFrame = 1;
    }

    void cDynamicPickup::ReplicateFieldsWrite()
    {
        Fun_Runtime::Vec3 v(m_Position);
        if (m_bEnablePositionReplication)
            ReplicateGlobalPosition(&v.v, eRP_Position);
        ReplicateUInt8(&m_nPickupState, eRP_PickupState);
    }

    void cDynamicPickup::ReplicateFieldsRead()
    {
        __vector4 vReplicated;
        if (ReplicateGlobalPosition(&vReplicated, eRP_Position))
        {
            Fun_Runtime::Vec3 vPosition;
            vPosition.Set(vReplicated.x, vReplicated.y, vReplicated.z);
            PICKUP::cPickupManager *pManager = PICKUP::g_pPickupManager;
            pManager->RemovePickupFromGrid(this);
            SetPosition(vPosition);
            pManager->AddPickupToGrid(this);
        }
        unsigned char nPickupState = m_nPickupState;
        if (ReplicateUInt8(&nPickupState, eRP_PickupState))
        {
            unsigned char nOldState = m_nPickupState;
            if (nPickupState != nOldState)
            {
                m_nPickupState = nPickupState;
                if (m_pGameMode)
                    m_pGameMode->OnPickupStateChanged(m_pNode, nOldState);
            }
        }
    }
}
