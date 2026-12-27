// GOM::tSpawnArgs (Crackdown 2): STAND-IN, what the spawning functions hand to the global manager (0x82656458). The
// name is ours. The fields and their order are those of RuffKing's cSpawner (GameObjectManager/cSpawner.h), whose Spawn
// functions call their parameter spawnArgs; CD2 points to the location instead of holding it, and has the importance
// after a flag. The flag is the spawn point's m_bPersistingObject (cSpawnPointBase +0x49). m_b28 and m_b29 are unnamed.
// Evidence: SpawnByPrototypeName (0x823D99B8) and its neighbour 0x823D9AA8, which fill in the same 0x2C bytes.
#ifndef GOM_TSPAWNARGS_H
#define GOM_TSPAWNARGS_H

#include "cd2/layout.h"
#include <string.h>
#include "fun_runtime/class.h"
#include "Activity/cSpawnPointBase.h"
#include "gom/manager.h"

namespace GOM
{
    struct tSpawnArgs
    {
        cNonGameBase *m_Spawned;
        cObjectPrototype *m_pPrototype;
        Activity::cSpawnPointBase *m_pSpawnPoint;
        const Fun_Runtime::Mtx *m_pLocation;
        cNonGameBase *m_pOwner;
        unsigned int m_nNetworkID;
        int m_nRole;
        float m_fInitialDamageFraction;
        bool m_bPersistingObject;
        int m_nGameImportance;
        bool m_b28;
        bool m_b29;

        // Inline: SpawnByPrototypeName stores every field after it has found the prototype, m_Spawned's zero among them,
        // as it does when the prototype is an argument.
        tSpawnArgs(cObjectPrototype *pPrototype, const Fun_Runtime::Mtx &mLocation, cNonGameBase *pOwner,
            unsigned int nNetworkID, Activity::cSpawnPointBase *pSpawnPoint, int nRole, float fInitialDamageFraction,
            int nGameImportance, bool b28, bool b29)
            : m_Spawned(0), m_pPrototype(pPrototype), m_pSpawnPoint(pSpawnPoint), m_pLocation(&mLocation), m_pOwner(pOwner),
              m_nNetworkID(nNetworkID), m_nRole(nRole), m_fInitialDamageFraction(fInitialDamageFraction),
              m_bPersistingObject(true), m_nGameImportance(nGameImportance), m_b28(b28), m_b29(b29)
        {
            if (pSpawnPoint)
                m_bPersistingObject = pSpawnPoint->IsPersistingObject();
        }

        CD2_LAYOUT_CHECKS(tSpawnArgs,
            CD2_SIZE(tSpawnArgs, 0x2C)
            CD2_OFFSET(tSpawnArgs, m_pLocation, 0xC)
            CD2_OFFSET(tSpawnArgs, m_nNetworkID, 0x14)
            CD2_OFFSET(tSpawnArgs, m_fInitialDamageFraction, 0x1C)
            CD2_OFFSET(tSpawnArgs, m_nGameImportance, 0x24)
            CD2_OFFSET(tSpawnArgs, m_b28, 0x28))
    };

    // CD2 0x82656458; RuffKing's name.
    cNonGameBase *Spawn(tSpawnArgs &spawnArgs);

    // CD2 0x82657308: BaseClass, or the nearest of its ancestors that the manager has prototypes for. The name is ours.
    const Fun_Runtime::cClass *FindPrototypeClass(cGameObjectManager *pManager, const Fun_Runtime::cClass &BaseClass);

    // CD2 0x823D99B8: finds the prototype under BaseClass and has the global manager spawn it. The name is ours, and so are
    // those of the parameters, which follow tSpawnArgs. Inline: cGrappler's unoptimized SpawnBolt (0x82633FF0) calls it and
    // still reserves stack slots for its locals, the 0x2C bytes of the arguments and the class.
    inline cNonGameBase *SpawnByPrototypeName(const Fun_Runtime::cClass &BaseClass, const char *pPrototypeName,
        const Fun_Runtime::Mtx &mLocation, cNonGameBase *pOwner, bool b28, int nRole, int nGameImportance,
        unsigned int nNetworkID, float fInitialDamageFraction, Activity::cSpawnPointBase *pSpawnPoint, bool b29)
    {
        if (pPrototypeName && strlen(pPrototypeName) >= 1)
        {
            const Fun_Runtime::cClass *pClass = FindPrototypeClass(g_pGameObjectManager, BaseClass);
            if (!pClass)
                pClass = &Fun_Runtime::cClass_NONE;
            tSpawnArgs spawnArgs(FindPrototypeByName(pPrototypeName, pClass), mLocation, pOwner, nNetworkID, pSpawnPoint,
                nRole, fInitialDamageFraction, nGameImportance, b28, b29);
            return Spawn(spawnArgs);
        }
        return 0;
    }
}

#endif // GOM_TSPAWNARGS_H
