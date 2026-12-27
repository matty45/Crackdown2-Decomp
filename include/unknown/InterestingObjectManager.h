// unknown::InterestingObjectManager: STAND-IN. CD2 registers a script type under this name ("InterestingObjectManager",
// parent "cScriptHost", initializer 0x82F85248); its constructor 0x82243420 builds it on a cScriptHost (primary table
// 0x82101EF0), points the inline array's end at +0x20 to +0x30, clears the two ID counters at +0x23C/+0x23E and stores
// this into 0x83800998 (its destructor 0x82452FA8 clears it). cStaticInterestingObject's object reaches it only through
// that pointer: HandleEvents (0x82455E78) appends the object to the array when there are fewer than 128 entries and
// takes the next value of +0x23C as its ID; the destructor (0x82455A98) clears entry ID - 1. The dynamic interesting
// object's constructor (0x82454350) takes its ID from +0x23E. Member names are ours; the layout after +0x240 is not
// recovered (do not allocate this type).
#ifndef UNKNOWN_INTERESTINGOBJECTMANAGER_H
#define UNKNOWN_INTERESTINGOBJECTMANAGER_H

#include "fun_runtime/scripthost.h"
#include "fun_runtime/vectorip.h"
#include "cd2/layout.h"

namespace unknown
{
    class cStaticInterestingObject;

    class InterestingObjectManager : public Fun_Runtime::cScriptHost
    {
    public:
        // CD2 0x83800998.
        static InterestingObjectManager *ms_pInstance;

        Fun_Runtime::cVectorip<cStaticInterestingObject *, 128> m_vStaticObjects;
    private:
        unsigned char m_unmodelled230[0x23C - 0x230];
    public:
        unsigned short m_nLastStaticObjectID;
        unsigned short m_nLastDynamicObjectID;

        CD2_LAYOUT_CHECKS(InterestingObjectManager,
            CD2_OFFSET(InterestingObjectManager, m_vStaticObjects, 0x20)
            CD2_OFFSET(InterestingObjectManager, m_nLastStaticObjectID, 0x23C)
            CD2_OFFSET(InterestingObjectManager, m_nLastDynamicObjectID, 0x23E))
    };
}

#endif // UNKNOWN_INTERESTINGOBJECTMANAGER_H
