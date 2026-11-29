// Damage::cHingedComponent (Crackdown 2): STAND-IN. RuffKing's hinged vehicle part (a door, bonnet or boot), a
// cVehicleComponent with Havok's breakable and entity listeners as further bases; none of its layout is modelled.
// Only BreakConstraint is declared: CD2 0x82602830, which cVehicleDamageManager::BreakConstraints (expanded in
// cVehicle::EnterGhostState, 0x826D4990) calls for each hinged component, as RuffKing's does.
#ifndef DAMAGE_CHINGEDCOMPONENT_H
#define DAMAGE_CHINGEDCOMPONENT_H

namespace Damage
{
    class cHingedComponent
    {
    public:
        void BreakConstraint();
    };
}

#endif // DAMAGE_CHINGEDCOMPONENT_H
