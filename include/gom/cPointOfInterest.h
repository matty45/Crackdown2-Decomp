// GOM::cPointOfInterest (Crackdown 2): names, layout and size (0x30, 16-byte aligned for its Vec3) from RuffKing's
// GameObjectManager/cPointOfInterest.h. CD2's cEquipment::SetUpPointsOfInterest (0x82605010) stores every member at
// RuffKing's offsets, and cHelicopter::RetPointOfInterest (0x826BDCC8) steps through its inline array 0x30 bytes at a time.
#ifndef GOM_CPOINTOFINTEREST_H
#define GOM_CPOINTOFINTEREST_H

#include "cd2/layout.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/vec3.h"

class cGameBase;

namespace GOM
{
    class cPointOfInterest
    {
    public:
        // Out of line in RuffKing (0x827525E0); CD2 expands it into cEquipment::SetUpPointsOfInterest.
        void Setup(cGameBase *pOwner, const Fun_Runtime::Mtx &Transform, char nType, unsigned char nPriority,
            float fScreenMaxRadius, float fScreenMinRadius, float fPrecisionAimOffsetX, float fPrecisionAimOffsetY)
        {
            m_pOwner = pOwner;
            m_vLocalPos = Transform.GetPos();
            m_nType = nType;
            m_nPriority = nPriority;
            m_fScreenMaxRadius = fScreenMaxRadius;
            m_fScreenMinRadius = fScreenMinRadius;
            m_fPrecisionAimOffsetX = fPrecisionAimOffsetX;
            m_fPrecisionAimOffsetY = fPrecisionAimOffsetY;
        }

    protected:
        Fun_Runtime::Vec3 m_vLocalPos;  // 0x0
        cGameBase *m_pOwner;            // 0x10
        char m_nType;                   // 0x14
        unsigned char m_nPriority;      // 0x15
        float m_fScreenMaxRadius;       // 0x18
        float m_fScreenMinRadius;       // 0x1C
        float m_fPrecisionAimOffsetX;   // 0x20
        float m_fPrecisionAimOffsetY;   // 0x24

        CD2_LAYOUT_CHECKS(cPointOfInterest,
            CD2_SIZE(cPointOfInterest, 0x30)
            CD2_OFFSET(cPointOfInterest, m_pOwner, 0x10)
            CD2_OFFSET(cPointOfInterest, m_fPrecisionAimOffsetY, 0x24))
    };
}

#endif // GOM_CPOINTOFINTEREST_H
