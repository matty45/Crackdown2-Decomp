// PHYSICS::cShapePhantomBody (STAND-IN): RuffKing's names and virtual order. CD2's table is 0x821393F8 and its destructor
// 0x82706268, which walks the 32 safe pointers at 0x70..0x270 backwards. RuffKing's m_pPhantom (0x10) and the buffer
// counts are its layout, not read by CD2 code written so far.
#ifndef PHYSICS_CSHAPEPHANTOMBODY_H
#define PHYSICS_CSHAPEPHANTOMBODY_H

#include "PHYSICS/cOBBox.h"
#include "cd2/layout.h"
#include "fun_runtime/retval.h"
#include "fun_runtime/safedeletablepointer.h"

class cGameBase;

namespace PHYSICS
{
    class cCustomAabbPhantom;

    class cShapePhantomBody
    {
    public:
        virtual ~cShapePhantomBody();
        virtual Fun_Runtime::RetVal Init(const cOBBox &OBBox, unsigned int nCollisionLayer);
        virtual Fun_Runtime::RetVal Term();
        virtual void Update();
        virtual void UpdateTransform(const Fun_Runtime::Mtx &Trans);
        virtual void AddToWorld();
        virtual void RemoveFromWorld();
        virtual bool IsInited() const;
        virtual unsigned int RetNumObjectsInPhantom();
        virtual cGameBase *RetObject(unsigned int i);
        virtual bool IsInPhantom(cGameBase *pGB);
        virtual void DrawOBB();
        virtual void DrawAABB();
        virtual void DrawObjectsInPhantom();

    protected:
        virtual void OnGameObjectEnter(cGameBase *pGB);
        virtual void OnGameObjectLeave(cGameBase *);
        virtual void OnGameObjectInside(cGameBase *);
        virtual bool IsValidObject(cGameBase *pGB);

        __declspec(align(16)) cCustomAabbPhantom *m_pPhantom;
        cOBBox m_OBBox;
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_aBodyPointer[2][16];
        unsigned int m_nCurrentBuffer;
        unsigned int m_nFillCount[2];

        CD2_LAYOUT_CHECKS(cShapePhantomBody,
            CD2_SIZE(cShapePhantomBody, 0x280)
            CD2_OFFSET(cShapePhantomBody, m_pPhantom, 0x10)
            CD2_OFFSET(cShapePhantomBody, m_OBBox, 0x20)
            CD2_OFFSET(cShapePhantomBody, m_aBodyPointer, 0x70)
            CD2_OFFSET(cShapePhantomBody, m_nCurrentBuffer, 0x270))
    };
}

#endif // PHYSICS_CSHAPEPHANTOMBODY_H
