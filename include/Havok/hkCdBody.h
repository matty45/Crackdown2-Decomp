// Reference Havok collision-body storage; the motion pointer can name a transform or motion state.
#ifndef HAVOK_HKCDBODY_H
#define HAVOK_HKCDBODY_H
#include "cd2/layout.h"
class hkShape;
class hkCollidable;
class hkCdBody
{
public:
    const hkShape *getShape() const { return m_shape; }
    const hkCdBody *getParent() const { return m_parent; }
    // Havok's: the outermost body of the chain is always the collidable. CD2 0x82707D70 expands the walk.
    const hkCollidable *getRootCollidable() const;
protected:
    const hkShape *m_shape;
    unsigned int m_shapeKey;
    const void *m_motion;
    const hkCdBody *m_parent;
    CD2_LAYOUT_CHECKS(hkCdBody,
        CD2_SIZE(hkCdBody, 0x10)
        CD2_OFFSET(hkCdBody, m_motion, 8))
};
#endif
