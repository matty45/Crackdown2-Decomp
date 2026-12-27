// src/PHYSICS/cOBBox.cpp
//
// RuffKing and Burn cOBBox.obj (Libraries/Shared/Physics/cOBBox.cpp). Only IsPenetratingPoint is here: the load bay's contact
// callbacks need it in their link, because the compiler lets their stores of the position sink below its loads only when it
// can see that this function does not keep the position's address.

#include "fun_runtime/class.h"
#include "PHYSICS/cOBBox.h"

namespace PHYSICS
{
    // Later builds test a sphere of radius zero instead. CD2 takes the point into the box's space and compares each axis
    // with the scale.
    bool cOBBox::IsPenetratingPoint(const Fun_Runtime::Vec3 &vPoint) const
    {
        Fun_Runtime::Vec3 vLocal = Fun_Runtime::Vec3(vPoint.x, vPoint.y, vPoint.z) - m_mtxTrans.GetPos();

        Fun_Runtime::Mtx mtxInverse(m_mtxTrans);
        mtxInverse.SetPos(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0, Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0,
                          Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0);
        Fun_Runtime::Invert(mtxInverse);
        Fun_Runtime::TransPointInPlace(vLocal, mtxInverse);

        if (vLocal.x > m_vecScale.x || vLocal.y > m_vecScale.y || vLocal.z > m_vecScale.z ||
            vLocal.x < -m_vecScale.x || vLocal.y < -m_vecScale.y || vLocal.z < -m_vecScale.z)
            return false;
        return true;
    }
}
