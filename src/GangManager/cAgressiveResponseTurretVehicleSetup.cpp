// src/GangManager/cAgressiveResponseTurretVehicleSetup.cpp
//
// Class: cAgressiveResponseTurretVehicleSetup (namespace: GangManager). Set up automatically: no function is matched
// yet. The address range and the evidence for it are in config/splits.txt; RuffKing's object for it is
// cAgressiveResponseTurretVehicleSetup.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/burn_peb_ref/Burn/Main/Source/Code/Libraries/Shared/GangManager/cAgressiveResponseTurretVehicleSetup.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/GangManager/cAgressiveResponseTurretVehicleSetup.cpp


// CD2 0x82FDBE70 (initializer) and 0x83040218 (at-exit destructor).

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "rws/classfactory.h"
#include "GangManager/cAgressiveResponseTurretVehicleSetup.h"
#include "gom/manager.h"
#include "cd2/memory.h"

namespace GangManager
{
    const char pcAgressiveResponseTurretVehicleSetupClassID[] = "cAgressiveResponseTurretVehicleSetup";

    RWS::CAttributeHandler *cAgressiveResponseTurretVehicleSetup::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cAgressiveResponseTurretVehicleSetup(packet);
    }

    const char *cAgressiveResponseTurretVehicleSetup::RetClassName() const
    {
        return "cAgressiveResponseTurretVehicleSetup";
    }

    void cAgressiveResponseTurretVehicleSetup::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        for (RWS::CAttributeCommandIterator it(attr, pcAgressiveResponseTurretVehicleSetupClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_VEH_PROTOTYPE:
            {
                RWS::RWSGUID guid = it->GetAs_RWSGUID();
                m_TurretTeamTemplate.pVehiclePrototype = GOM::FindPrototypeById(guid);
                break;
            }
            case CMD_DRIVER_PROTOTYPE:
            {
                RWS::RWSGUID guid = it->GetAs_RWSGUID();
                m_TurretTeamTemplate.pDriverPrototype = GOM::FindPrototypeById(guid);
                break;
            }
            // CD2 tests each list's count before it clears the index, so the loops stand in a guard.
            case CMD_TURRET_LIST:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                m_TurretTeamTemplate.nNumTurrets = nNum;
                if (nNum > 0)
                {
                    for (unsigned int i = 0; i < nNum; i++)
                    {
                        RWS::RWSGUID guid = pList->GetGUID(i);
                        m_TurretTeamTemplate.apTurretPrototypes[i] = GOM::FindPrototypeById(guid);
                    }
                }
                break;
            }
            case CMD_WEAPON_LIST:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                if (nNum > 0)
                {
                    for (unsigned int i = 0; i < nNum; i++)
                    {
                        RWS::RWSGUID guid = pList->GetGUID(i);
                        m_TurretTeamTemplate.apWeaponPrototypes[i] = GOM::FindPrototypeById(guid);
                    }
                }
                break;
            }
            case CMD_GUNNER_LIST:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                if (nNum > 0)
                {
                    for (unsigned int i = 0; i < nNum; i++)
                    {
                        RWS::RWSGUID guid = pList->GetGUID(i);
                        m_TurretTeamTemplate.apGunnerPrototypes[i] = GOM::FindPrototypeById(guid);
                    }
                }
                break;
            }
            case CMD_APPEARANCE_PROBABILITY:
                m_fProbability = it->GetAs_Real();
                break;
            case CMD_LEVEL_MIN:
                m_nValidFromLevel = it->GetAs_Int32();
                break;
            case CMD_LEVEL_MAX:
                m_nValidToLevel = it->GetAs_Int32();
                break;
            }
        }
        if (attr.IsInstanceCreationPacket())
            m_EventHandler.Register(this, attr.GetInstanceId());
    }

    static RWS::CClassFactory::CRegistrar cAgressiveResponseTurretVehicleSetupRegistrar(
        "cAgressiveResponseTurretVehicleSetup", cAgressiveResponseTurretVehicleSetup::MakeNew, 0x68, false);
}
