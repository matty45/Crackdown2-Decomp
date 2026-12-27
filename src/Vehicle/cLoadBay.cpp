// src/Vehicle/cLoadBay.cpp: Vehicle::cLoadBay (include/Vehicle/cLoadBay.h; the class and file names are ours). The file
// owns the functions of the class's table 0x821394A0 and the two they and cTruck call, 0x82707700 to 0x82707E38.

#include "Vehicle/cLoadBay.h"
#include "Havok/hkContactPoint.h"
#include "Havok/hkContactPointAddedEvent.h"
#include "Havok/hkContactPointConfirmedEvent.h"
#include "Havok/hkContactPointMaterial.h"
#include "Havok/hkContactPointRemovedEvent.h"
#include "Havok/hkRigidBody.h"
#include "PHYSICS/PhysicsConversions.h"

namespace Vehicle
{
    void cLoadBay::Init(PHYSICS::cBody *pOwner, const PHYSICS::cOBBox &box)
    {
        m_pOwner = pOwner;
        m_Box = box;
        m_vOffset = box.m_mtxTrans.GetPos();
        m_bActive = true;
    }

    void cLoadBay::contactPointConfirmedCallback(hkContactPointConfirmedEvent &event)
    {
        if (!m_bActive)
            return;

        hkWorldObject *pObjectA = hkGetWorldObject(&event.m_collidableA);
        hkWorldObject *pObjectB = hkGetWorldObject(&event.m_collidableB);
        hkWorldObject *pOther = pObjectA == m_pOwner->Ret_pRB() ? pObjectB : pObjectA;
        PHYSICS::cBody *pBody = static_cast<PHYSICS::cBody *>(pOther->getProperty(0).getPtr());
        Fun_Runtime::Vec3 vPosition;
        hkVector4ToVec3(event.m_contactPoint->getPosition(), vPosition);
        if (m_Box.IsPenetratingPoint(vPosition))
            HoldBody(pBody);
    }

    void cLoadBay::contactPointRemovedCallback(hkContactPointRemovedEvent &event)
    {
        if (!m_bActive)
            return;

        hkEntity *pEntityA = event.m_entityA;
        hkEntity *pEntityB = event.m_entityB;
        hkEntity *pOther = pEntityA == m_pOwner->Ret_pRB() ? pEntityB : pEntityA;
        PHYSICS::cBody *pBody = static_cast<PHYSICS::cBody *>(pOther->getProperty(0).getPtr());
        for (int i = 0; i < MAX_BODIES; ++i)
        {
            if (static_cast<PHYSICS::cBody *>(m_aBodies[i].m_pBody) == pBody)
            {
                // CD2 asks for both positions, the body's first, in one expression (the two results live side by side) and
                // drops the outcome, as Update does with the owner's.
                m_pOwner->RetScriptPosition() - m_aBodies[i].m_pBody->RetScriptPosition();
                m_aBodies[i].m_pBody = 0;
                break;
            }
        }
    }

    void cLoadBay::Update()
    {
        if (!m_bActive || !m_pOwner)
            return;

        Fun_Runtime::Mtx matrix(m_pOwner->RetTransform());
        matrix.TranslatePre(m_vOffset);
        m_Box.m_mtxTrans = matrix;
        for (int i = 0; i < MAX_BODIES; ++i)
        {
            if (m_aBodies[i].m_pBody)
            {
                Fun_Runtime::Vec3 vPosition = m_aBodies[i].m_pBody->RetScriptPosition();
                m_pOwner->RetScriptPosition();
                hkVector4 vVelocity(vPosition.x, vPosition.y, vPosition.z);
                m_pOwner->Ret_pRB()->getPointVelocity(vVelocity, vVelocity);
                vVelocity(1) -= 0.05f;
                m_aBodies[i].m_pBody->Ret_pRB()->setLinearVelocity(vVelocity);
            }
        }
    }

    void cLoadBay::HoldBody(PHYSICS::cBody *pBody)
    {
        bool bHeld = false;
        for (int i = 0; i < MAX_BODIES; ++i)
        {
            if (m_aBodies[i].m_pBody == pBody)
            {
                m_aBodies[i].m_nContactCount = 6;
                bHeld = true;
                break;
            }
        }
        if (!bHeld)
        {
            for (int i = 0; i < MAX_BODIES; ++i)
            {
                if (!m_aBodies[i].m_pBody)
                {
                    m_aBodies[i].m_pBody = pBody;
                    m_aBodies[i].m_nContactCount = 6;
                    break;
                }
            }
        }
    }

    void cLoadBay::contactPointAddedCallback(hkContactPointAddedEvent &event)
    {
        if (!m_bActive)
            return;

        hkGetWorldObject(event.m_bodyA.getRootCollidable());
        hkGetWorldObject(event.m_bodyA.getRootCollidable());
        m_pOwner->Ret_pRB();
        Fun_Runtime::Vec3 vPosition;
        hkVector4ToVec3(event.m_contactPoint->getPosition(), vPosition);
        if (m_Box.IsPenetratingPoint(vPosition))
            event.m_contactPointMaterial->setFriction(10.0f);
    }
}
