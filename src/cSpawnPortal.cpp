// src/cSpawnPortal.cpp
//
// Class: cSpawnPortal (namespace: unknown). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; the class is not in RuffKing.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/cSpawnPortal.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/retval.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "Prop/cHingedProp.h"
#include "rws/classfactory.h"
#include "PLAYER/cPlayer.h"
#include "unknown/cSpawnPortal.h"
#include "cd2/memory.h"
#include <new>

namespace unknown
{
    const Fun_Runtime::cClass *cSpawnPortal::ms_pcSpawnPortalClass = &cSpawnPortal::StaticCreateClass();

    Fun_Runtime::cClass &cSpawnPortal::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cSpawnPortalClass = new Fun_Runtime::cClass(0x1025, "cSpawnPortal", 0xEC0);
        return *cSpawnPortalClass;
    }

    static RWS::CClassFactory::CRegistrar cSpawnPortalRegistrar(
        "cSpawnPortal", cSpawnPortal::MakeNew, 0xEC0, false);

    // CD2 0x82FF8C10: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cSpawnPortalcHingedPropInheritRegistrar(
        unknown::cSpawnPortal::StaticCreateClass(), Prop::cHingedProp::StaticCreateClass());

    // CD2 0x82FF8CC8: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cSpawnPortalSpawningRegistrar(
        cSpawnPortal::StaticCreateClass(), cSpawnPortal::SpawnFromPrototype);

    RWS::CAttributeHandler *cSpawnPortal::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cSpawnPortalPrototype(packet);
    }

    const char *cSpawnPortal::RetClassName() const
    {
        return "cSpawnPortal";
    }

    RWS::CAttributeHandler *cSpawnPortal::SpawnFromPrototype(GOM::cObjectPrototype *pPrototype, void *pMem)
    {
        if (pMem)
            return new (pMem) cSpawnPortal(pPrototype);
        return 0;
    }

    const Fun_Runtime::cClass &cSpawnPortal::RetClass() const
    {
        return *ms_pcSpawnPortalClass;
    }

    bool cSpawnPortal::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcSpawnPortalClass->IsA(c);
    }

    // CD2 0x8273E238 has no derived cleanup beyond vtable restoration.
    cSpawnPortal::~cSpawnPortal()
    {
    }

    // CD2 0x8273E2F0: keeps the portal active while a nearby player is present.
    bool cSpawnPortal::TryActivate()
    {
        if (m_iActiveCounter > 0)
        {
            if (IsInMinState())
            {
                m_iActiveCounter--;
                RetScriptPosition();
                return false;
            }
            return true;
        }
        if (!IsLocalPlayerNearby())
            return false;
        if (m_iActiveCounter < 1)
        {
            m_iActiveCounter++;
            return true;
        }
        return false;
    }

    // CD2 0x8273E3C0: alternates rotation direction with the proximity counter.
    void cSpawnPortal::TickUpdate(float fDeltaTime)
    {
        Prop::cHingedProp::TickUpdate(fDeltaTime);
        if (m_iActiveCounter > 0)
            RotToMin();
        else
            RotToMax();
    }

    // CD2 0x8273E418: squared distance from the local player, with vertical distance halved.
    bool cSpawnPortal::IsLocalPlayerNearby() const
    {
        for (int i = 0; i < 2; ++i)
        {
            if (i == 0 && PLAYER::cPlayer::g_pLocalPlayer != 0)
            {
                Fun_Runtime::Vec3 vPlayerPos = PLAYER::cPlayer::g_pLocalPlayer->RetScriptPosition();
                Fun_Runtime::Vec3 vPortalPos = RetScriptPosition();
                Fun_Runtime::Vec4 vDiff;
                vDiff = __vsubfp(vPlayerPos, vPortalPos);
                vDiff.Y() *= 0.5f;
                if (__vmsum3fp(vDiff, vDiff).x < 16.0f)
                    return true;
            }
        }
        return false;
    }

    // CD2 0x8273E528: forwards to cHingedProp's slot 13.
    void cSpawnPortal::HandleAttributes(GOM::cObjectPrototype *pPrototype)
    {
        Prop::cHingedProp::HandleAttributes(pPrototype);
    }

    void cSpawnPortal::cSpawnPortalPrototype::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        Prop::cHingedProp::cHingedPropPrototype::HandleAttributes(packet);
    }

    Fun_Runtime::RetVal cSpawnPortal::cSpawnPortalPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }
}
