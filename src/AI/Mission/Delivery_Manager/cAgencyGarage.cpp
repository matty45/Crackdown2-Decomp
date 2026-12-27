// src/AI/Mission/Delivery_Manager/cAgencyGarage.cpp
//
// Class: cAgencyGarage (namespace: AI). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cAgencyGarage.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/AI/Mission/Delivery_Manager/cAgencyGarage.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/AI/Mission/Delivery_Manager/cAgencyGarage.cpp


// CD2 0x82479BC8.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "AI/cAgencyGarage.h"
#include "gom/object_prototype.h"
#include "SaveGame/cSaveStream.h"

namespace AI
{
    const Fun_Runtime::cClass &cAgencyGarage::RetClass() const
    {
        return *ms_pcAgencyGarageClass;
    }

    bool cAgencyGarage::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcAgencyGarageClass->IsA(c);
    }

    RWS::CAttributeHandler *cAgencyGarage::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cAgencyGarage;
    }

    const char *cAgencyGarage::RetClassName() const
    {
        return "cAgencyGarage";
    }

    // CD2 0x8247AAB8: the prototype GUID's last word identifies a store entry; the level is its 1-based array index.
    char cAgencyGarage::RetLevelVehicleUnlockedAt(unsigned int nPrototypeGUID)
    {
        for (int i = 0; i < 6; ++i)
        {
            cPrototypeVector &v = m_vLevelVehicles[i];
            cPrototypeVector::const_iterator it = v.begin();
            cPrototypeVector::const_iterator end = v.end();
            for (; it != end; ++it)
            {
                if ((*it)->InqInstanceId()->m_Data[3] == nPrototypeGUID)
                    return (char)(i + 1);
            }
        }
        return -1;
    }

    // CD2 0x8247AB10.
    char cAgencyGarage::RetLevelFirearmUnlockedAt(unsigned int nPrototypeGUID)
    {
        for (int i = 0; i < 6; ++i)
        {
            cPrototypeVector &v = m_vLevelFirearms[i];
            cPrototypeVector::const_iterator it = v.begin();
            cPrototypeVector::const_iterator end = v.end();
            for (; it != end; ++it)
            {
                if ((*it)->InqInstanceId()->m_Data[3] == nPrototypeGUID)
                    return (char)(i + 1);
            }
        }
        return -1;
    }

    // CD2 0x8247AB68.
    char cAgencyGarage::RetLevelExplosiveUnlockedAt(unsigned int nPrototypeGUID)
    {
        for (int i = 0; i < 6; ++i)
        {
            cPrototypeVector &v = m_vLevelExplosives[i];
            cPrototypeVector::const_iterator it = v.begin();
            cPrototypeVector::const_iterator end = v.end();
            for (; it != end; ++it)
            {
                if ((*it)->InqInstanceId()->m_Data[3] == nPrototypeGUID)
                    return (char)(i + 1);
            }
        }
        return -1;
    }

    // CD2 0x8247ABC0.
    void cAgencyGarage::SavePrototypes(SaveGame::cSaveStream *pStream, const cPrototypeVector &aPrototypes)
    {
        unsigned short nCount = static_cast<unsigned short>(aPrototypes.size());
        pStream->WriteSimple(nCount);
        for (cPrototypeVector::const_iterator it = aPrototypes.begin(), itEnd = aPrototypes.end(); it != itEnd; ++it)
            pStream->WriteSimple(*(*it)->InqInstanceId());
    }

    // CD2 0x8247AC60. This override lives in the cLoadSaveObject subobject at +0x20, so the stored-vector
    // members (0x28/0x38/0x48) appear at +8/+0x18/+0x28 as CD2's code does.
    void cAgencyGarage::Save(SaveGame::cSaveStream *pStream)
    {
        SavePrototypes(pStream, m_vStoredVehicles);
        SavePrototypes(pStream, m_vStoredFirearms);
        SavePrototypes(pStream, m_vStoredExplosives);
    }

    // CD2 0x82F8B1E8 (initializer) and 0x8303B100 (at-exit destructor).
    static RWS::CClassFactory::CRegistrar cAgencyGarageRegistrar(
        "cAgencyGarage", cAgencyGarage::MakeNew, 0x380, false);
}

