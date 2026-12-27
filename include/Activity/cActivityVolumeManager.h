// Activity::cActivityVolumeManager: STAND-IN for the one method CD2's scaffolded code calls. Names from RuffKing
// (ActivityManager/ActivityVolume/cActivityVolumeManager.h).
#ifndef ACTIVITY_CACTIVITYVOLUMEMANAGER_H
#define ACTIVITY_CACTIVITYVOLUMEMANAGER_H

namespace Fun_Runtime { class Vec3; }

namespace Activity
{
    class cActivityVolumeManager
    {
    public:
        // CD2 0x823D7370 walks the volumes in use and asks each for the point.
        bool IsPointInsideAnyActivityVolume(const Fun_Runtime::Vec3 &vecPoint) const;
    };
}

#endif // ACTIVITY_CACTIVITYVOLUMEMANAGER_H
