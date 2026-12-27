// Reference Havok collidable layout; no instances are constructed by the current decompilation.
#ifndef HAVOK_HKCOLLIDABLE_H
#define HAVOK_HKCOLLIDABLE_H
#include "Havok/hkCdBody.h"
#include "Havok/hkTypedBroadPhaseHandle.h"
#include "Havok/hkCollidableQualityType.h"
class hkCollidable : public hkCdBody
{
protected:
    int m_ownerOffset;
    hkTypedBroadPhaseHandle m_broadPhaseHandle;
public:
    int getType() const { return m_broadPhaseHandle.getType(); }
    // Havok's own body (HAVOK_INLINES in tools/cd2.py): the collidable is embedded in its owner and keeps the distance to
    // it, a value that only exists at run time. CD2 adds the word at +0x10 to the collidable's address (0x82274738).
    void *getOwner() const { return const_cast<char *>(reinterpret_cast<const char *>(this) + m_ownerOffset); }
    // Havok's inline setter; cVehicle::SetCollisionQuality (0x826D4D58) stores the halfword at +0x2E of the rigid
    // body (the collidable at +0x14, its handle at +0x14, the quality at +6), as RuffKing's does.
    void setQualityType(hkCollidableQualityType type) { m_broadPhaseHandle.m_objectQualityType = (unsigned short)type; }
    float m_allowedPenetrationDepth;
    CD2_LAYOUT_CHECKS(hkCollidable,
        CD2_SIZE(hkCollidable, 0x24)
        CD2_OFFSET(hkCollidable, m_broadPhaseHandle, 0x14))
};

inline const hkCollidable *hkCdBody::getRootCollidable() const
{
    const hkCdBody *body = this;
    while (body->m_parent)
        body = body->m_parent;
    return static_cast<const hkCollidable *>(body);
}
#endif
