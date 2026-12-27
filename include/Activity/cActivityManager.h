// STAND-IN for the deletion interface only. Names from RuffKing's
// ActivityManager/cActivityManager.h and .cpp; CD2 0x823CC5D8 queues a safe
// pointer for deletion. CD2 singleton creation is 0x822C4D18 and its pointer
// is read by cGasCanister::NotifyDetonation (0x82743D58).
#ifndef ACTIVITY_CACTIVITYMANAGER_H
#define ACTIVITY_CACTIVITYMANAGER_H

#include "Activity/cActivityVolumeManager.h"
#include "Activity/cPersistenceManager.h"
#include "cd2/layout.h"

class cNonGameBase;
namespace Activity
{
    class cActivityManager;
    extern cActivityManager *g_pActivityManager;

    class cActivityManager
    {
    public:
        static cActivityManager &CreateActivityManager();
        static cActivityManager &RetActivityManager()
        {
            if (!g_pActivityManager)
                CreateActivityManager();
            return *g_pActivityManager;
        }
        bool RequestDelete(cNonGameBase *);
        // CD2 0x823CCF90 (name ours): takes a terminating object out of the volumes its flags name (cNonGameBase::Term).
        void RemoveFromActivityVolumes(cNonGameBase *pObject, unsigned char nAVFlags);
        // RuffKing's accessor; cNonGameBase::IsInsideAnyActivityVolume (0x82653F38) forms the member's address.
        cActivityVolumeManager &RetActivityVolumeManager() { return m_ActivityVolumeMgr; }
        // RuffKing's accessor; cNonGameBase::Persist (0x82653E88) forms the member's address.
        cPersistenceManager &RetPersistenceManager() { return m_PersistenceMgr; }

    private:
        unsigned char m_unknown0[0xA0];
        cActivityVolumeManager m_ActivityVolumeMgr;             // 0xA0 (the size is not modelled)
        unsigned char m_unknownA1[0x1D0 - 0xA1];
        cPersistenceManager m_PersistenceMgr;                   // 0x1D0 (the size is not modelled)

        CD2_LAYOUT_CHECKS(cActivityManager,
            CD2_OFFSET(cActivityManager, m_ActivityVolumeMgr, 0xA0)
            CD2_OFFSET(cActivityManager, m_PersistenceMgr, 0x1D0))
    };
}

#endif
