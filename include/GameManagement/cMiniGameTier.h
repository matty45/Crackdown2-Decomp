// GameManagement::cMiniGameTier: RuffKing's class, whose size (0x64) CD2's factory and registrar confirm, and its
// members. CD2's cGameModeManager::UnlockMiniGameTiers (0x82840AC0) reads the list at 0x18, the unlocked flag at 0x48
// and the next tier at 0x4C.
#ifndef GameManagement_cMiniGameTier_H
#define GameManagement_cMiniGameTier_H

#include "GameManagement/cGameModeStartZone.h"
#include "editor/guid_event_handler.h"
#include "fun_runtime/allocator.h"
#include "fun_runtime/stringc.h"
#include "rws/attributes.h"
#include <list>

namespace GameManagement
{
    class cMiniGameTier : public RWS::CAttributeHandler
    {
    public:
        typedef std::list<cGameModeStartZone *, Fun_Runtime::cAllocator<cGameModeStartZone *> > tMiniGameList;

        cMiniGameTier(); // CD2 0x82884718; the factory passes only this
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // Out of line in RuffKing (0x82A3A138); CD2 expands it in cGameModeManager::UnlockMiniGameTiers (0x82840AC0).
        void Unlock()
        {
            if (!m_bUnlocked)
            {
                for (tMiniGameList::iterator it = m_lMiniGames.begin(), end = m_lMiniGames.end(); it != end; ++it)
                    (*it)->UnLock();
                m_bUnlocked = true;
            }
        }
        cMiniGameTier *RetNextTier() const { return m_pNextTier; }

    private:
        tMiniGameList m_lMiniGames;                             // 0x18
        Fun_Runtime::cStringc m_sName;                          // 0x24
        unsigned int m_nTierID;                                 // 0x40
        unsigned int m_nTierIndex;                              // 0x44
        bool m_bUnlocked;                                       // 0x48
        bool m_bComplete;                                       // 0x49
        cMiniGameTier *m_pNextTier;                             // 0x4C
        Editor::cGUIDEventHandler<cMiniGameTier> m_EventHandler; // 0x50

        CD2_LAYOUT_CHECKS(cMiniGameTier,
            CD2_SIZE(cMiniGameTier, 0x64)
            CD2_OFFSET(cMiniGameTier, m_lMiniGames, 0x18)
            CD2_OFFSET(cMiniGameTier, m_bUnlocked, 0x48)
            CD2_OFFSET(cMiniGameTier, m_pNextTier, 0x4C))
    };
}

#endif
