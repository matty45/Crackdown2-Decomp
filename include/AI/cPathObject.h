// AI::cPathObject (Crackdown 2): STAND-IN for the name and base only. RuffKing's cPathObject.h declares
// `class cPathObject : public Kaim::CPathObject`; CD2's IsAIEntityOwner (0x82744E50) compares a Kaim::CEntity pointer
// with cPathObjectOwner::m_pPathObject, which needs that ancestry. Layout and virtuals are not modelled.
#ifndef AI_CPATHOBJECT_H
#define AI_CPATHOBJECT_H

#include "Kaim/CPathObject.h"

namespace AI
{
    class cPathObject : public Kaim::CPathObject
    {
    };
}

#endif // AI_CPATHOBJECT_H
