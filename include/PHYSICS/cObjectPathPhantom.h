// PHYSICS::cObjectPathPhantom (STAND-IN): RuffKing's names and virtual order. CD2's table is 0x82139390; its deleting
// destructor (0x82707EA0) unlinks the safe pointer at 0x294 and calls cShapePhantomBody's destructor.
#ifndef PHYSICS_COBJECTPATHPHANTOM_H
#define PHYSICS_COBJECTPATHPHANTOM_H

#include "PHYSICS/cShapePhantomBody.h"

namespace PHYSICS
{
    class cDynamicBody;

    class cObjectPathPhantom : public cShapePhantomBody
    {
    public:
        // Inline: cVehicleTrainer's destructor (0x82783498) expands it for its phantom.
        virtual ~cObjectPathPhantom() {}
        virtual Fun_Runtime::RetVal Init(cDynamicBody *pOwner, float fMinRange, float fMaxRange, float fTimeAhead,
            float fVolume, unsigned int nCollisionLayer);
        virtual Fun_Runtime::RetVal Term();
        virtual void Reset(cDynamicBody *pOwner);
        virtual void Update();

    protected:
        virtual void OnGameObjectEnter(cGameBase *pGB);
        virtual bool IsValidObject(cGameBase *pGB);
        virtual float CalcWidth();
        virtual float CalcRange();
        virtual Fun_Runtime::Vec3 CalcPosition();
        virtual Fun_Runtime::Vec3 CalcDirection();
        virtual Fun_Runtime::Mtx CalcTransformation();

        float m_fTimeAhead;
        float m_fRange;
        float m_fMinRange;
        float m_fMaxRange;
        float m_fVolume;
        Fun_Runtime::cSafeDeletablePointer<cDynamicBody> m_pOwner;

        CD2_LAYOUT_CHECKS(cObjectPathPhantom,
            CD2_SIZE(cObjectPathPhantom, 0x2B0)
            CD2_OFFSET(cObjectPathPhantom, m_pOwner, 0x294))
    };
}

#endif // PHYSICS_COBJECTPATHPHANTOM_H
