// unknown::cRenegadesGameMode: STAND-IN, only the list of the arenas' profiles. CD2 keeps the list (0x8392F0D8) with the
// game mode, not with cRenegadesProfile: its initializer (0x8301E040) and its at-exit destructor (0x83044190) follow the
// ones of cRenegadesGameModePrototype's registrar, and push_back's copy (0x82878D28) lies with the game mode's functions.
// The class is not in RuffKing; its name follows its prototype's, the members' names are ours.
#ifndef unknown_cRenegadesGameMode_H
#define unknown_cRenegadesGameMode_H

#include "fun_runtime/vector.h"

namespace unknown
{
    class cRenegadesProfile;

    class cRenegadesGameMode
    {
    public:
        static void RegisterProfile(cRenegadesProfile *pProfile) { ms_vProfiles.push_back(pProfile); }
        static void UnregisterProfile(cRenegadesProfile *pProfile)
        {
            for (Fun_Runtime::cVector<cRenegadesProfile *>::iterator it = ms_vProfiles.begin(); it != ms_vProfiles.end();)
            {
                if (*it == pProfile)
                    it = ms_vProfiles.erase(it);
                else
                    ++it;
            }
        }

    private:
        static Fun_Runtime::cVector<cRenegadesProfile *> ms_vProfiles;
    };
}

#endif
