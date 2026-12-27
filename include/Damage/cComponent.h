// Damage::cComponent (Crackdown 2): STAND-IN with the members up to the collision model. Names from RuffKing
// (Damage/cComponent.h, 0x1C bytes: the damage scale, the mass and the component's morph sections follow). CD2's
// cDamageMorphManager::CalcHitMaterial (0x825FC378) and cMorphSection::IsValidHitLocation (0x825FC970) read the model at +4.
#ifndef DAMAGE_CCOMPONENT_H
#define DAMAGE_CCOMPONENT_H

#include "cd2/layout.h"

namespace PHYSICS { class cObjectModel; }

namespace Damage
{
    class cComponent
    {
    public:
        virtual ~cComponent();

        const PHYSICS::cObjectModel *m_pCollision;  // 0x4

        CD2_LAYOUT_CHECKS(cComponent,
            CD2_OFFSET(cComponent, m_pCollision, 4))
    };
}

#endif
