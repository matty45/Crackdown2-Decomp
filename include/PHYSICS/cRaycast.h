// PHYSICS::cRayCast: RuffKing's static helper class (Physics/cRaycast.h). Only what CD2's modelled code calls.
#ifndef PHYSICS_CRAYCAST_H
#define PHYSICS_CRAYCAST_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"

class hkCollidable;
class cGameBase;
struct hkShapeRayCastOutput;
struct hkWorldRayCastInput;
struct hkWorldRayCastOutput;

namespace PHYSICS
{
    class cBody;
    class cCustomMaterial;

    // STAND-IN: RuffKing's name. CD2 0x82693928 clears the first word, sets +0x20 to 1.0 when nothing is hit, and hands
    // the rest to the function that fills it in. Field names ours.
    struct tRayCastResult
    {
        // RuffKing's and Burn's names and layout. CD2's FillInResults (0x82274678) writes all three.
        cBody *pBody;                 // 0x0
        Fun_Runtime::Vec3 HitNormal;  // 0x10
        float fMinDist;               // 0x20, the fraction of the ray's length

        // Declared, not implicit: cGrappler's unoptimized TickBoltFlying calls it for the whole object (0x823DA5E8), which
        // only builds the vector; an implicit one would be a call of the vector's constructor.
        tRayCastResult() {}

        CD2_LAYOUT_CHECKS(tRayCastResult,
            CD2_SIZE(tRayCastResult, 0x30)
            CD2_OFFSET(tRayCastResult, pBody, 0x0)
            CD2_OFFSET(tRayCastResult, HitNormal, 0x10)
            CD2_OFFSET(tRayCastResult, fMinDist, 0x20))
    };

    class cRayCast
    {
    private:
        // RuffKing's names and signatures; CD2 0x822ABB40 and 0x82274270.
        static void CastThatRay(const hkCollidable *ignoreCollidable, const cBody *ignoreBody, const hkWorldRayCastInput &input,
            hkWorldRayCastOutput &output);
        static bool CastThatRayBoolian(const hkCollidable *ignoreCollidable, const cBody *ignoreBody,
            const hkWorldRayCastInput &input);
        // RuffKing's name and signature; CD2 0x82274678.
        static bool FillInResults(hkShapeRayCastOutput &output, const hkCollidable *pCollidable, tRayCastResult *pRayResult,
            cCustomMaterial *pMaterialInfo);

    public:
        // RuffKing's name; CD2 0x82693928 has no material parameter. It casts against one object: the collision filter
        // is told to match the collidable and the body.
        static bool CastRayObject(const Fun_Runtime::Vec3 &Start, const Fun_Runtime::Vec3 &End, tRayCastResult *pRayResult,
            const hkCollidable *TestCollidable, const cBody *TestBody);
        // RuffKing's name for the overload that takes the filter word (its CastRay does too); CD2 0x822EE790.
        static bool CastRayFilterInfo(const Fun_Runtime::Vec3 &Start, const Fun_Runtime::Vec3 &End, unsigned int nFilterInfo,
            tRayCastResult *pRayResult, const hkCollidable *ignoreCollidable, const cBody *ignoreBody,
            cCustomMaterial *pMaterialInfo);
    };
}

#endif // PHYSICS_CRAYCAST_H
