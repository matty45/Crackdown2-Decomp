// PHYSICS::tDamageBox (Crackdown 2): RuffKing's name and members: the box around one damageable part of a model.
// SphereAABBCheck (0x825FC870) reads the two corners at +0 and +0x10.
#ifndef PHYSICS_TDAMAGEBOX_H
#define PHYSICS_TDAMAGEBOX_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"

namespace PHYSICS
{
    struct tDamageBox
    {
        Fun_Runtime::Vec3 Min;
        Fun_Runtime::Vec3 Max;

        CD2_LAYOUT_CHECKS(tDamageBox,
            CD2_SIZE(tDamageBox, 0x20)
            CD2_OFFSET(tDamageBox, Max, 0x10))
    };
}

#endif
