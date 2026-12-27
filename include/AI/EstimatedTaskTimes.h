// The time the game's own work is estimated to take, by kind, which its callbacks report to Kynapse's
// CTimeManager::RunEstimatedTaskCallBack. CD2 keeps the estimates in one float array at 0x8373B820 (read at +0xC..+0x24 by
// 20 functions, each of which passes its entry on); no reference build has it, so the array's and the entries' names are
// ours.
#ifndef AI_ESTIMATEDTASKTIMES_H
#define AI_ESTIMATEDTASKTIMES_H

namespace AI
{
    enum eEstimatedTask
    {
        kEstimatedTask_EventNotify = 5 // cSafeDeletable slot 2 of a script host (0x8276F150), cPlayer's and cAiPlayer's
    };

    extern float g_fEstimatedTaskTimes[];
}

#endif // AI_ESTIMATEDTASKTIMES_H
