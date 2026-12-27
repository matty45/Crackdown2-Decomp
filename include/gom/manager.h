// GOM prototype lookup: STAND-IN declaration for the CD2 entry at 0x82656920.
// CD2 takes a GUID in r3 and searches the GUID table of the global manager;
// it has no explicit manager argument. FindPrototypeById is Burn's name for
// the later cGameObjectManager member; the free-function spelling is ours.
#ifndef GOM_MANAGER_H
#define GOM_MANAGER_H

#include "rws/attributes.h"

namespace Fun_Runtime { class cClass; class Mtx; }
class cNonGameBase;

namespace GOM
{
    class cObjectPrototype;
    cObjectPrototype *FindPrototypeById(const RWS::RWSGUID &);
    // CD2 0x82656808 takes only the name and class filter (r3/r4).
    // RuffKing names the later manager member FindPrototypeByName.
    cObjectPrototype *FindPrototypeByName(const char *, const Fun_Runtime::cClass *);
    // CD2 0x82656550 handles activity deletion, then queues the object with the global manager.
    // Reference manager-member name; like the lookups above, CD2 takes no explicit manager argument.
    void DeleteGameObject(cNonGameBase *);
    // RuffKing's manager members; again CD2 passes only the object: 0x82656078, 0x82656300 and 0x82656388.
    void RegisterPrototype(cObjectPrototype *pPrototype);
    void RegisterGameObject(cNonGameBase *pNGB);
    void UnRegisterGameObject(cNonGameBase *pNGB);

    // RuffKing's name; CD2 0x83800C58. The class is not modelled.
    class cGameObjectManager;
    extern cGameObjectManager *g_pGameObjectManager;

    // CD2 0x8309DA3C, initially -1: the IDs given to objects without one count down (cNonGameBase::AutoAssignUniqueID,
    // 0x82653B10). The function's name is RuffKing's (out of line there); the variable's is ours.
    extern int g_nNextUniqueID;
    inline int RetNextUniqueID() { return g_nNextUniqueID--; }
}

#endif
