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
        // cVehicle::OpenSeatDoor (0x826D6E40) calls the door's Open through vtable slot 7 (0x1C/4). The slots before
        // it are not modelled; CD2's real base chain supplies them, so these only fix the index. Names are ours.
        virtual void vf0();
        virtual void vf1();
        virtual void vf2();
        virtual void vf3();
        virtual void vf4();
        virtual void vf5();
        virtual void vf6();
        virtual bool Open(float f);     // 7
        void BreakConstraint();
    };
}

#endif // DAMAGE_CHINGEDCOMPONENT_H
