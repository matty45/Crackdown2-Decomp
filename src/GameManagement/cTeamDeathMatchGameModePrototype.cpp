// src/GameManagement/cTeamDeathMatchGameModePrototype.cpp
//
// Class: cTeamDeathMatchGameModePrototype (namespace: GameManagement). Set up automatically: no function is matched
// yet. The address range and the evidence for it are in config/splits.txt; RuffKing's object for it is
// cTeamDeathMatchGameMode.obj.
//
// No reference layout: the class is in neither later build, so its layout comes from CD2's code alone.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/GameManagement/cTeamDeathMatchGameModePrototype.cpp


// CD2 0x83018738 (initializer) and 0x83043DA8 (at-exit destructor).

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "GameManagement/cTeamDeathMatchGameModePrototype.h"

namespace GameManagement
{
    const char *cTeamDeathMatchGameModePrototype::RetClassName() const
    {
        return "cTeamDeathMatchGameModePrototype";
    }

    int cTeamDeathMatchGameModePrototype::vf12()
    {
        return 0x4E20;
    }

    int cTeamDeathMatchGameModePrototype::RetStringID() const
    {
        return 0xF99B8095;
    }

    static RWS::CClassFactory::CRegistrar cTeamDeathMatchGameModePrototypeRegistrar(
        "cTeamDeathMatchGameModePrototype", cTeamDeathMatchGameModePrototype::MakeNew, 0x190, false);
}
