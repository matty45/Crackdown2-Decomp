// src/Equip/DLCWeapons/cProxMine.cpp
//
// Class: cProxMine (namespace: Equip). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cProxMine.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Equipment/DLCWeapons/cProxMine.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/Equip/DLCWeapons/cProxMine.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/retval.h"
#include "Equip/cCWSatchelCharge.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/proto_registrar.h"
#include "rws/classfactory.h"
#include "Equip/cProxMine.h"
#include "VFX/cGlobalLightManager.h"
#include "UI/Map.h"
#include "VFX/cParticleEffectInstance.h"
#include "cd2/memory.h"

namespace Equip
{
    const Fun_Runtime::cClass *cProxMine::ms_pcProxMineClass = &cProxMine::StaticCreateClass();

    Fun_Runtime::cClass &cProxMine::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cProxMineClass = new Fun_Runtime::cClass(0x13265, "cProxMine", 0xB10);
        return *cProxMineClass;
    }

    static RWS::CClassFactory::CRegistrar cProxMineRegistrar(
        "cProxMine", cProxMine::MakeNew, 0xB10, false);

    // CD2 0x82FD0470: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cProxMineSpawningRegistrar(
        cProxMine::StaticCreateClass(), cProxMine::SpawnFromPrototype);

    // CD2 0x82FD03B8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cProxMinecCWSatchelChargeInheritRegistrar(
        Equip::cProxMine::StaticCreateClass(), Equip::cCWSatchelCharge::StaticCreateClass());

    RWS::CAttributeHandler *cProxMine::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cProxMinePrototype(packet);
    }

    const char *cProxMine::RetClassName() const
    {
        return "cProxMine";
    }

    const Fun_Runtime::cClass &cProxMine::RetClass() const
    {
        return *ms_pcProxMineClass;
    }

    bool cProxMine::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcProxMineClass->IsA(c);
    }

    // CD2 0x8261FB48 has no derived cleanup beyond vtable restoration.
    cProxMine::~cProxMine()
    {
    }

    RWS::CAttributeHandler *cProxMine::SpawnFromPrototype(GOM::cObjectPrototype *, void *memory)
    {
        if (memory)
            return new (memory) cProxMine;
        return 0;
    }

    __forceinline void cProxMine::ReleaseProxLight()
    {
        if (m_pProxLight)
            VFX::cGlobalLightManager::ReturnLight(&m_pProxLight);
    }

    __forceinline void cProxMine::ReleaseProxVFX()
    {
        if (m_pProxVFX)
        {
            m_pProxVFX->FadeOut(0.2f, true);
            m_pProxVFX->SetAsOrphan();
            m_pProxVFX->Release();
            m_pProxVFX = 0;
        }
    }

    void cProxMine::ReplicateInitialFields()
    {
        cCWSatchelCharge::ReplicateInitialFields();
        g_pActiveReplicationClass->_AllocateUInt8(m_nFriendlyID, 0x1F,
            static_cast<sReplicatedField::etReplicatedFieldState>(
                sReplicatedField::WriteFastOnChange | sReplicatedField::WriteReliable));
    }

    void cProxMine::ReplicateFields()
    {
        cCWSatchelCharge::ReplicateFields();
        ReplicateUInt8(&m_nFriendlyID, 0x1F);
    }

    void cProxMine::Unstick()
    {
        cCWSatchelCharge::Unstick();
        ReleaseProxLight();
        ReleaseProxVFX();
    }

    Fun_Runtime::RetVal cProxMine::Term()
    {
        UI::Map::RemoveMarker(UI::Map::eMarkerType_ProxMine, this);
        ReleaseProxLight();
        ReleaseProxVFX();
        return cCWSatchelCharge::Term();
    }

    bool cProxMine::Trigger(unsigned char)
    {
        if (!m_bStuck)
        {
            Reorient(Fun_Runtime::YAxis, RetScriptPosition());
            NowStuck();
        }
        return false;
    }

    // CD2 keeps this forwarding override as a tail call to the satchel implementation.
    void cProxMine::Reorient(const Fun_Runtime::Vec3 &up, const Fun_Runtime::Vec3 &position)
    {
        cCWSatchelCharge::Reorient(up, position);
    }

    Fun_Runtime::RetVal cProxMine::cProxMinePrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
