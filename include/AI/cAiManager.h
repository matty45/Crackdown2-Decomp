// AI::cAiManager (Crackdown 2): STAND-IN for the object that 0x83800958 points at. RuffKing's cAiManager.h names the
// class, its instance pointer, Instance() and m_pNavigationManager, whose first member is the pedestrian graph:
// cStaticInterestingObject's 0x82455B90 reads that through 0x64, where RuffKing's member is 4 bytes in, so CD2's class has
// 0x60 bytes more ahead of it. The other members and their names are ours, from the functions that read them.
#ifndef AI_CAIMANAGER_H
#define AI_CAIMANAGER_H

#include "cd2/layout.h"

namespace AI
{
    class cNavigationManager;

    class cAiManager
    {
    public:
        static cAiManager *Instance() { return s_pAiManager; }
        cNavigationManager *RetNavigationManager() const { return m_pNavigationManager; }

        unsigned char m_unmodelled0[0x64];
        cNavigationManager *m_pNavigationManager;   // 0x64
        unsigned char m_unmodelled68[0x78 - 0x68];
        // The spatial query tree that cCharacterEntityIF::IsPointLocked's two out-of-line helpers search.
        void *m_pQueryTree;                         // 0x78
        // CD2 0x824AE038/0x824AE5C0 pass these to Kaim::CTimeManager::RequestPeriodic: IDs of registered periodic
        // tasks. The names are ours, after the freak states that use them.
        unsigned char m_unmodelled7C[0xE8 - 0x7C];
        int m_nIdleTaskID;                          // 0xE8
        unsigned char m_unmodelledEC[0xF0 - 0xEC];
        int m_nCirclingTaskID;                      // 0xF0

    private:
        static cAiManager *s_pAiManager; // CD2 0x83800958

        CD2_LAYOUT_CHECKS(cAiManager,
            CD2_OFFSET(cAiManager, m_pNavigationManager, 0x64)
            CD2_OFFSET(cAiManager, m_pQueryTree, 0x78)
            CD2_OFFSET(cAiManager, m_nIdleTaskID, 0xE8)
            CD2_OFFSET(cAiManager, m_nCirclingTaskID, 0xF0))
    };
}

#endif // AI_CAIMANAGER_H
