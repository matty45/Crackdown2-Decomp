// STAND-IN: opaque Havok rigid-body declaration for the primary hkEntity conversion and external calls.
// cBody's reference-named m_pRigidBody has this type; the beacon's PreAddToPhysicsWorld calls the entity API.
// No fields or complete object size are modelled or used.
#ifndef HAVOK_HKRIGIDBODY_H
#define HAVOK_HKRIGIDBODY_H
#include "Havok/hkEntity.h"
#include "Havok/hkRigidMotion.h"
class hkRigidBody : public hkEntity
{
public:
    // CD2 0x82BD3280: void setPosition(hkVector4 const &), called by cBody::ForcePosition (0x82684238).
    void setPosition(const hkVector4 &position);
    // CD2 0x82BD2DC0; motion-type interface name agrees with the reference Havok API.
    // The final enum types are not recovered yet; moving-platform 0x8273AD74 passes 1 and 0.
    void setMotionType(hkMotion::MotionType type, int activationState, int collisionFilterMode);
    // Havok's API: cProp's firearms damage effect (0x8272B1F0) asks the motion for its type and scales the damage's
    // force by the motion's inverse mass.
    hkMotion::MotionType getMotionType() const { return m_motion->getType(); }
    // Havok's API: cProp::ResetHavokPhysics (0x8272AC60) copies the motion's transform and sets it on the new body.
    const hkTransform &getTransform() const { return static_cast<const hkRigidMotion *>(m_motion)->getTransform(); }
    void setTransform(const hkTransform &transform);    // CD2 0x82BD3358
    float getMassInv() const { return static_cast<const hkRigidMotion *>(m_motion)->m_massInv; }
    const hkVector4 &getLinearVelocity() const
    {
        return static_cast<const hkRigidMotion *>(m_motion)->getLinearVelocity();
    }
    // RuffKing's (Havok's) inline forwarders to the motion.
    void getPointVelocity(const hkVector4 &p, hkVector4 &vecOut) const
    {
        static_cast<const hkRigidMotion *>(m_motion)->getPointVelocity(p, vecOut);
    }
    void setLinearVelocity(const hkVector4 &newVel)
    {
        activate();
        static_cast<hkRigidMotion *>(m_motion)->setLinearVelocity(newVel);
    }
};
#endif
