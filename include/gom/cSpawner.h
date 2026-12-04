// GOM::cSpawner (Crackdown 2): STAND-IN. RuffKing's class (GameObjectManager/cSpawner.h) holds its location matrix
// m_mLocation at +0x10; CD2's starts with it: cWeaponisedHelicopter::Reinitialise (0x826E1D40) passes the spawner's
// address to the weapon setup (0x826E1DB0) where Init (0x826E1C78) passes the object's transform, and the setup reads the
// matrix's position row at +0x30. CD2's cGameBase::Init (0x826508E0) reads three floats at +0x94..+0x9C, so the rest of
// the layout differs from RuffKing's as well; it is not modelled.
#ifndef GOM_CSPAWNER_H
#define GOM_CSPAWNER_H

#include "fun_runtime/mtx.h"

namespace GOM
{
    class cSpawner
    {
    public:
        Fun_Runtime::Mtx m_mLocation;   // 0x0 (RuffKing's name)
    };
}

#endif // GOM_CSPAWNER_H
