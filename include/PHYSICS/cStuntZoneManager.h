// PHYSICS::STUNT_ZONE::cStuntZoneManager: STAND-IN. RuffKing's cUniqueStuntManager.h names the class, its global pointer
// (CD2 0x83800F78) and the two methods; CD2's cGameModeManager calls Activate (0x827117F8) when the mini games are
// turned on (0x82841550). The members are not modelled yet.
#ifndef PHYSICS_CSTUNTZONEMANAGER_H
#define PHYSICS_CSTUNTZONEMANAGER_H

#include "SaveGame/cLoadSaveObject.h"

namespace PHYSICS
{
    namespace STUNT_ZONE
    {
        class cStuntZoneManager : public SaveGame::cLoadSaveObject
        {
        public:
            // CD2's body never reads r3 (it takes the manager from the global) and its callers pass none.
            static void Activate();
            void Deactivate();
        };

        extern cStuntZoneManager *g_pStuntZoneManager;
    }
}

#endif
