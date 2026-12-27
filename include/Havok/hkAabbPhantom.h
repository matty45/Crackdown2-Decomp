// Havok's AABB phantom, derived from hkPhantom. cPulse::Stop (0x8260F400) removes its phantom from the primary world and
// releases it through hkWorldObject::removeReference (0x82BD2300). STAND-IN: the fields are not modelled; the size is
// the one CD2 allocates (0xA0, cSucknBlowGun 0x82638640).
#ifndef HAVOK_HKAABBPHANTOM_H
#define HAVOK_HKAABBPHANTOM_H
#include "Havok/hkMemory.h"
#include "Havok/hkPhantom.h"
class hkAabbPhantom : public hkPhantom
{
public:
    // CD2 0x822138B8: the box, then the collision filter of the phantom's collidable (+0x30).
    hkAabbPhantom(const hkAabb &aabb, unsigned int collisionFilterInfo);

    // Havok's HK_DECLARE_REFOBJECT_ALLOCATOR: the block remembers its size for the matching delete.
    void *operator new(unsigned int nbytes)
    {
        hkAabbPhantom *b = static_cast<hkAabbPhantom *>(hkMemory::getInstance().allocateChunk(nbytes, HK_MEMORY_CLASS_PHANTOM));
        b->m_memSizeAndFlags = static_cast<unsigned short>(nbytes);
        return b;
    }

    virtual hkMotionState *getMotionState();
    virtual int getType() const;
    virtual void calcAabb(hkAabb &);
    virtual void addOverlappingCollidable(hkCollidable *);
    virtual bool isOverlappingCollidableAdded(hkCollidable *);
    virtual void removeOverlappingCollidable(hkCollidable *);
    virtual hkPhantom *clone();

private:
    unsigned char m_unmodelled50[0xA0 - 0x50];

    CD2_LAYOUT_CHECKS(hkAabbPhantom, CD2_SIZE(hkAabbPhantom, 0xA0))
};
#endif
