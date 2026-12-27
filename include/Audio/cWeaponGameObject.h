// Audio::cWeaponGameObject (Crackdown 2): STAND-IN. RuffKing's class: an empty object (one byte) whose functions work on
// the weapon's cPhysicsBodyGameObject. CD2's take no object of their own: Init (0x82832A60) reads the weapon type in its
// first argument and the game object in its second, so they are static here.
#ifndef AUDIO_CWEAPONGAMEOBJECT_H
#define AUDIO_CWEAPONGAMEOBJECT_H

namespace Audio
{
    class cPhysicsBodyGameObject;

    class cWeaponGameObject
    {
    public:
        static void Init(const char *pszWeaponType, cPhysicsBodyGameObject *pGameObject); // CD2 0x82832A60
        static void StartFiring(bool bFiredByPlayer, int nFirearmsLevel, bool bOneShot, bool bLoop,
            cPhysicsBodyGameObject *pGameObject); // CD2 0x82342B48
        static void StopFiring(cPhysicsBodyGameObject *pGameObject); // CD2 0x822E9C68
    };
}

#endif // AUDIO_CWEAPONGAMEOBJECT_H
