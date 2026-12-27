// STAND-IN: reference rigid-motion storage over the complete hkMotion base.
// CD2 calcMPH (0x82699F08) reaches linear velocity through hkEntity's motion pointer, then +0xD0.
// Only nonvirtual accessors used by reconstructed code are exposed; this type is never instantiated.
#ifndef HAVOK_HKRIGIDMOTION_H
#define HAVOK_HKRIGIDMOTION_H
#include "Havok/hkMotion.h"
#include "Havok/hkMotionState.h"

class hkMatrix3;
class hkRigidMotion : public hkMotion
{
public:
    hkMotionState m_motionState;
    float m_massInv;
    float m_particleMinInertiaDiagInv;
    float m_linearDamping;
    float m_angularDamping;
    hkVector4 m_linearVelocity;
    hkVector4 m_angularVelocity;
    const hkVector4 &getLinearVelocity() const { return m_linearVelocity; }
    const hkTransform &getTransform() const { return m_motionState.getTransform(); }
    const hkVector4 &getCenterOfMassInWorld() const { return m_motionState.getSweptTransform().m_centerOfMass1; }
    // RuffKing's: the velocity of a point fixed to the body. CD2 expands it in cLoadBay::Update (0x827079F8).
    void getPointVelocity(const hkVector4 &p, hkVector4 &vecOut) const
    {
        hkVector4 relPos;
        relPos.setSub4(p, getCenterOfMassInWorld());
        vecOut.setCross(m_angularVelocity, relPos);
        vecOut.add4(m_linearVelocity);
    }

    // RuffKing's virtuals after hkMotion's (vtable offsets 0x20 to 0x74 there); CD2 calls 0x54 (setLinearVelocity).
    virtual void setMass(float);
    virtual void setMassInv(float);
    virtual void getInertiaLocal(hkMatrix3 &) const = 0;
    virtual void getInertiaWorld(hkMatrix3 &) const = 0;
    virtual void setInertiaLocal(const hkMatrix3 &) = 0;
    virtual void setInertiaInvLocal(const hkMatrix3 &) = 0;
    virtual void getInertiaInvLocal(hkMatrix3 &) const = 0;
    virtual void getInertiaInvWorld(hkMatrix3 &) const = 0;
    virtual void setCenterOfMassInLocal(const hkVector4 &);
    virtual void setPosition(const hkVector4 &);
    virtual void setRotation(const hkQuaternion &);
    virtual void setPositionAndRotation(const hkVector4 &, const hkQuaternion &);
    virtual void setTransform(const hkTransform &);
    virtual void setLinearVelocity(const hkVector4 &);          // 0x54
    virtual void setAngularVelocity(const hkVector4 &);         // 0x58
    CD2_LAYOUT_CHECKS(hkRigidMotion,
        CD2_SIZE(hkRigidMotion, 0xF0)
        CD2_OFFSET(hkRigidMotion, m_motionState, 0x10)
        CD2_OFFSET(hkRigidMotion, m_linearVelocity, 0xD0))
};
#endif
