// ExplosionManager::eDetonationType: RuffKing's enumeration (InitiateExplosion's first parameter); the values
// are not checked against CD2's code but for eDT_Water: CD2's cProp::Detonate (0x8272D2C0) passes 6 for a prop in water,
// where RuffKing's passes eDT_Water, 5 there. So CD2 has one more type before it, whose name is unknown.
#ifndef EXPLOSIONMANAGER_EDETONATIONTYPE_H
#define EXPLOSIONMANAGER_EDETONATIONTYPE_H

namespace ExplosionManager
{
    enum eDetonationType
    {
        eDT_None = 0,
        eDT_Explosion,
        eDT_UV,
        eDT_Acid,
        eDT_FreakDeath,
        eDT_Water = 6,
        eDT_HERound,
        eDT_Max
    };
}

#endif // EXPLOSIONMANAGER_EDETONATIONTYPE_H
