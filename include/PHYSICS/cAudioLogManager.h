// PHYSICS::cAudioLogManager (Crackdown 2): STAND-IN. Names from RuffKing (Physics/cAudioLogManager.h), without its debug
// page members. CD2 creates it (0x18 bytes, table 0x82139BFC, pointer 0x83800E24) with the pickup manager (0x8270B320);
// its destructor is 0x827108B0.
#ifndef PHYSICS_CAUDIOLOGMANAGER_H
#define PHYSICS_CAUDIOLOGMANAGER_H

#include "GDb/cDebugPageHandler.h"
#include "cd2/layout.h"
#include "fun_runtime/vector.h"

namespace PHYSICS
{
    class cAudioLogContainer;

    class cAudioLogManager : public GDb::cDebugPageHandler
    {
    public:
        cAudioLogManager() : m_nTotalAudioLogs(0) {}
        virtual ~cAudioLogManager();

    private:
        Fun_Runtime::cVector<cAudioLogContainer *> m_vAudioLogContainers;   // 0x4
        unsigned int m_nTotalAudioLogs;                                     // 0x14

        CD2_LAYOUT_CHECKS(cAudioLogManager,
            CD2_SIZE(cAudioLogManager, 0x18)
            CD2_OFFSET(cAudioLogManager, m_nTotalAudioLogs, 0x14))
    };
    extern cAudioLogManager *g_pAudioLogManager;

    // RuffKing's names; CD2 expands both in the pickup manager's (0x8270B320, 0x8270B3C8).
    inline void InitAudioLogManager() { g_pAudioLogManager = new cAudioLogManager; }
    inline void TermAudioLogManager()
    {
        if (g_pAudioLogManager)
        {
            delete g_pAudioLogManager;
            g_pAudioLogManager = 0;
        }
    }
}

#endif // PHYSICS_CAUDIOLOGMANAGER_H
