// PHYSICS::cCustomGroupFilter (Physics/cCollisionFilter.h): the world's collision filter. STAND-IN: RuffKing's members and
// offsets, which CD2 has too: 0x82693928 stores the match mode at 0xBB and the collidable at 0xBC, and 0x822B1E18 the
// safe pointer at 0xC0. The virtuals are not declared, since no table of it is built here.
#ifndef PHYSICS_CCUSTOMGROUPFILTER_H
#define PHYSICS_CCUSTOMGROUPFILTER_H

#include "Havok/hkGroupFilter.h"
#include "PHYSICS/cBody.h"
#include "fun_runtime/safedeletablepointer.h"

class hkCollidable;

namespace PHYSICS
{
    class cCustomGroupFilter : public hkGroupFilter
    {
    private:
        unsigned int m_nFilter;                                            // 0x9C
        hkCollidable *m_pTestCollidable;                                   // 0xA0
        hkCollidable *m_pIgnoreCollidable;                                 // 0xA4
        Fun_Runtime::cSafeDeletablePointer<cBody> m_pIgnoreGameObject;     // 0xA8
        bool m_bTestMode;                                                  // 0xB8
        bool m_bWorldCastMode;                                             // 0xB9
        bool m_bDebugOutput;                                               // 0xBA
        bool m_bObjectMatchMode;                                           // 0xBB
        hkCollidable *m_pMatchCollidable;                                  // 0xBC
        Fun_Runtime::cSafeDeletablePointer<cBody> m_pMatchGameObject;      // 0xC0

    public:
        unsigned __int64 m_WillsCollisionLookupTable[64]; // 0xD0

        // RuffKing's name. CD2 expands it in 0x82693928 and 0x826954E8: the store, and at the end the call of 0x8268BF68.
        void SetObjectMatchMode(bool bState)
        {
            m_bObjectMatchMode = bState;
            if (!bState)
                ClearMatch();
        }
        void SetMatchCollidable(hkCollidable *pMatchCollidable) { m_pMatchCollidable = pMatchCollidable; }
        // RuffKing's name; CD2 0x822B1E18.
        void SetMatchBody(cBody *pMatchBody);
        // CD2 0x8268BF68: forgets the collidable and the body (RuffKing's SetObjectMatchMode does it in place). Name ours.
        void ClearMatch();

        CD2_LAYOUT_CHECKS(cCustomGroupFilter,
            CD2_SIZE(cCustomGroupFilter, 0x2D0)
            CD2_OFFSET(cCustomGroupFilter, m_nFilter, 0x9C)
            CD2_OFFSET(cCustomGroupFilter, m_pIgnoreGameObject, 0xA8)
            CD2_OFFSET(cCustomGroupFilter, m_bObjectMatchMode, 0xBB)
            CD2_OFFSET(cCustomGroupFilter, m_pMatchCollidable, 0xBC)
            CD2_OFFSET(cCustomGroupFilter, m_pMatchGameObject, 0xC0)
            CD2_OFFSET(cCustomGroupFilter, m_WillsCollisionLookupTable, 0xD0))
    };
}

#endif // PHYSICS_CCUSTOMGROUPFILTER_H
