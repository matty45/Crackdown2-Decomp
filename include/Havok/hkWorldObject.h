// STAND-IN: pointer-only primary-base conversion, named by Burn's Havok world-object declaration.
// The reference storage is now modelled in full; CD2 hkEntity::m_motion at +0x50 confirms its extent.
#ifndef HAVOK_HKWORLDOBJECT_H
#define HAVOK_HKWORLDOBJECT_H
#include "Havok/hkBool.h"
#include "Havok/hkReferencedObject.h"
#include "Havok/hkLinkedCollidable.h"
#include "Havok/hkProperty.h"
#include "Havok/hkWorldOperation.h"
class hkWorld;
class hkMotionState;
class hkWorldObject : public hkReferencedObject
{
public:
    // RuffKing's names and values. CD2 0x82274678 compares the type of a collidable's broad phase handle with 1 and 2.
    enum BroadPhaseType
    {
        BROAD_PHASE_INVALID = 0,
        BROAD_PHASE_ENTITY = 1,
        BROAD_PHASE_PHANTOM = 2,
        BROAD_PHASE_MAX_ID = 3
    };

    virtual hkWorldOperation::Result setShape(hkShape *);
    const hkCollidable *getCollidable() const { return &m_collidable; }
    // RuffKing's hkWorldObject::getWorld() const (inline there), returning m_world at +8.
    hkWorld *getWorld() const { return m_world; }
    // RuffKing's (Havok's) name; CD2 0x82BD22E0 (30 callers), called by cEquipment::EnterGhostState as RuffKing's.
    void addReference();
    // RuffKing's and Burn's (Havok's) name: CD2 0x82BD2300, beside addReference in hkdynamics.lib(hkWorldObject.obj).
    // It hides hkReferencedObject's inline removeReference: cTruck::RemoveWedge calls this out of line, and the
    // whole-program LTCG model inlines the base's body there when the call names the base's function.
    void removeReference();
    hkCollidable *getCollidableRw() { return &m_collidable; }
    // Havok's names; RuffKing has both out of line (0x825013E8, 0x822D8D18), CD2 only getProperty (0x82298B28).
    inline hkBool hasProperty(unsigned int key) const;
    inline hkPropertyValue getProperty(unsigned int key) const;
protected:
    virtual hkMotionState *getMotionState() = 0;
public:
    // Read directly by game code: cEquipment::EnterGhostState (0x82605B90) tests its rigid body's world with an
    // unsigned compare of the loaded word, where an inline accessor's result compares signed (cmpwi).
    hkWorld *m_world;
protected:
    void *m_userData;
    const char *m_name;
    hkLinkedCollidable m_collidable;
    hkArray<hkProperty> m_properties;
    CD2_LAYOUT_CHECKS(hkWorldObject,
        CD2_SIZE(hkWorldObject, 0x50)
        CD2_OFFSET(hkWorldObject, m_collidable, 0x14)
        CD2_OFFSET(hkWorldObject, m_properties, 0x44))
};

inline hkBool hkWorldObject::hasProperty(unsigned int key) const
{
    for (int i = 0; i < m_properties.getSize(); i++)
        if (m_properties[i].m_key == key)
            return true;
    return false;
}

inline hkPropertyValue hkWorldObject::getProperty(unsigned int key) const
{
    for (int i = 0; i < m_properties.getSize(); i++)
        if (m_properties[i].m_key == key)
            return m_properties[i].m_value;
    hkPropertyValue returnValue;
    returnValue.m_data = 0;
    return returnValue;
}

// Burn's name (Havok's): the world object that a collidable belongs to.
inline hkWorldObject *hkGetWorldObject(const hkCollidable *collidable)
{
    return static_cast<hkWorldObject *>(collidable->getOwner());
}
#endif
