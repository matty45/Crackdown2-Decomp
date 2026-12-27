// Audio::cAmbienceZoneGameObject (Crackdown 2): STAND-IN. Name, base and the two static functions from RuffKing
// (Audio/cAmbienceZoneGameObject.h). ZoneManager::cAmbienceZone (0x8280FB78, 0x8280FC20) calls both with its name's
// characters, the first also with its indoor flag. The object's own members are not modelled.
#ifndef AUDIO_CAMBIENCEZONEGAMEOBJECT_H
#define AUDIO_CAMBIENCEZONEGAMEOBJECT_H

#include "Audio/cGameObject.h"

namespace Audio
{
    class cAmbienceZoneGameObject : public cGameObject
    {
    public:
        static void PostEnterEvent(const wchar_t *string, bool indoor);    // CD2 0x82838718
        static void PostExitEvent(const wchar_t *string);                  // CD2 0x828389E8
    };
}

#endif // AUDIO_CAMBIENCEZONEGAMEOBJECT_H
