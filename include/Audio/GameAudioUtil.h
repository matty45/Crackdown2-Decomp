// Audio::ScopedProfile (Crackdown 2): Burn's class and header (Audio/GameAudioUtil.h; the static ms_nReferenceCount and
// the constructor's profile name are its). CD2 expands both members around its audio calls: the constructor counts the
// static at 0x838015E0 up and the destructor counts it down; no code uses the name (the profile strings themselves are
// not in CD2, so the names the callers pass are ours).
#ifndef AUDIO_GAMEAUDIOUTIL_H
#define AUDIO_GAMEAUDIOUTIL_H

namespace Audio
{
    class ScopedProfile
    {
    public:
        ScopedProfile(const char *) { ++ms_nReferenceCount; }
        ~ScopedProfile() { --ms_nReferenceCount; }

    private:
        ScopedProfile(const ScopedProfile &);
        ScopedProfile &operator=(const ScopedProfile &);

        static int ms_nReferenceCount;    // CD2 0x838015E0
    };
}

#endif // AUDIO_GAMEAUDIOUTIL_H
