// Activity::cPersistenceManager: STAND-IN for the one method CD2's scaffolded code calls. Class, method and enumerator
// names from RuffKing (ActivityManager/Persistence/cPersistenceManager.h).
#ifndef ACTIVITY_CPERSISTENCEMANAGER_H
#define ACTIVITY_CPERSISTENCEMANAGER_H

class cNonGameBase;

namespace Activity
{
    // Why an object is kept after its activity volume has gone.
    enum ePersistenceType
    {
        ePT_Interaction = 0,
        ePT_Damage,
        ePT_Num,
    };

    class cPersistenceManager
    {
    public:
        // CD2 0x823D9140.
        void AddPersistingObject(cNonGameBase *pObject, ePersistenceType nType);
    };
}

#endif // ACTIVITY_CPERSISTENCEMANAGER_H
