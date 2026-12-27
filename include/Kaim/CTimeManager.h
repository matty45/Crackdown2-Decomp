// Kaim::CTimeManager (Crackdown 2): STAND-IN for RenderWare AI's (Kynapse) task scheduler (RuffKing's
// core/kytimemanager.h). CD2's GetInstance (0x82C3C550) allocates the same 0x54 bytes and keeps the instance at
// 0x832D5074; its constructor (0x82280230) resets s_currentFrameStart (0x832D5078) and s_estimatedIntraFrameTime
// (0x832D5084); RequestPeriodic (0x82C3BF88) reads m_periodicCount, m_taskPeriodicity and m_entityInfo at RuffKing's
// offsets. Only what CD2's game code uses is declared.
#ifndef KAIM_CTIMEMANAGER_H
#define KAIM_CTIMEMANAGER_H

#include "cd2/layout.h"
#include "Kaim/CEntity.h"
#include "Kaim/CObject.h"

namespace Kaim
{
    class CTimeManager : public CObject
    {
    public:
        class CEntityInfo;
        class CTeamInfo;

        static CTimeManager &GetInstance();
        // Whether the entity may run the periodic task now: its period has passed since the last use.
        unsigned char RequestPeriodic(int taskId, const CEntity &entity);
        // Inline in CD2: the game's callbacks call GetInstance and add to the static (0x8276F150).
        void RunEstimatedTaskCallBack(float fEstimatedTime) { s_estimatedIntraFrameTime += fEstimatedTime; }

    private:
        unsigned int m_periodicCount;      // 0x4
        unsigned int m_aperiodicCount;     // 0x8
        unsigned int m_estimatedCount;     // 0xC
        char **m_periodicTaskNames;        // 0x10
        char **m_aperiodicTaskNames;       // 0x14
        char **m_estimatedTaskNames;       // 0x18
        float m_kaimTpf;                   // 0x1C
        float *m_taskTpf;                  // 0x20
        int *m_taskCallMax;                // 0x24
        float *m_taskPriority;             // 0x28
        float *m_taskPeriodicity;          // 0x2C
        float *m_taskEstimatedConsumption; // 0x30
        CEntityInfo *m_entityInfo;         // 0x34
        CTeamInfo *m_teamInfo;             // 0x38
        float *m_lastAperiodicTaskUse;     // 0x3C
        float *m_currentFrameTaskTime;     // 0x40
        int *m_currentFrameTaskCall;       // 0x44
        int *m_entityOrder;                // 0x48
        int m_nextEntityId;                // 0x4C
        unsigned char m_noMoreTime;        // 0x50

        static float s_currentFrameStart;       // CD2 0x832D5078
        static float s_estimatedIntraFrameTime; // CD2 0x832D5084

        CD2_LAYOUT_CHECKS(CTimeManager,
            CD2_SIZE(CTimeManager, 0x54)
            CD2_OFFSET(CTimeManager, m_periodicCount, 0x4)
            CD2_OFFSET(CTimeManager, m_taskPeriodicity, 0x2C)
            CD2_OFFSET(CTimeManager, m_entityInfo, 0x34))
    };
}

#endif // KAIM_CTIMEMANAGER_H
