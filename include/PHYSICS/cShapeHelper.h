// PHYSICS::cShapeHelper: RuffKing's name (Physics/cShapeHelper.h), static functions that read Havok's shapes. Only those that
// the ray cast needs are declared.
#ifndef PHYSICS_CSHAPEHELPER_H
#define PHYSICS_CSHAPEHELPER_H

class hkCollidable;

namespace PHYSICS
{
    class cColData;
    class cCustomMaterial;

    class cShapeHelper
    {
    public:
        // The subpart of the mesh that a shape key of the static environment belongs to. CD2 0x82703838.
        static int GetMoppSubPartNumber(const hkCollidable *pCollidable, unsigned int Key);
        // CD2 expands it in every caller (config/expanded_functions.txt).
        static const cCustomMaterial &RetCustomMaterial_MOPP(cColData *pColData, const hkCollidable *Collidable, unsigned int Key);
    };
}

#endif // PHYSICS_CSHAPEHELPER_H
