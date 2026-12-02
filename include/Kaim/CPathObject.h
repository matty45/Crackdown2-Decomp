// Kaim::CPathObject (Crackdown 2): STAND-IN for the name and base only. RuffKing's kypathobject.h declares
// `class CPathObject : public Kaim::CEntity`; CD2's IsAIEntityOwner (0x82744E50) compares a Kaim::CEntity pointer with
// the owner's AI::cPathObject, which needs that ancestry. Layout and virtuals are not modelled.
#ifndef KAIM_CPATHOBJECT_H
#define KAIM_CPATHOBJECT_H

#include "Kaim/CEntity.h"

namespace Kaim
{
    class CPathObject : public Kaim::CEntity
    {
    };
}

#endif // KAIM_CPATHOBJECT_H
