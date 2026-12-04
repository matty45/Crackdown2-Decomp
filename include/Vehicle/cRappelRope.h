// Vehicle::cRappelRope (Crackdown 2): STAND-IN. Name, layout and the safe pointer at +0x354 from RuffKing
// (Vehicle/cRappelRope.h, 0x370 bytes, as in CD2: cHelicopter holds four at 0x1E50, before the timer at 0x2C10 and
// m_pCarriedObj at 0x2C14, RuffKing's member order). CD2's table 0x8213479C has the one slot, the deleting destructor
// (0x826CAB80). The destructor removes the rope segments (0x826CB310) and destroys m_pRappeller; cHelicopter's
// destructor (0x826B9DE0) expands it for each rope, so it is inline here.
#ifndef VEHICLE_CRAPPELROPE_H
#define VEHICLE_CRAPPELROPE_H

#include "cd2/layout.h"
#include "fun_runtime/safedeletablepointer.h"

class cGameBase;

namespace Vehicle
{
    class cRappelRope
    {
    public:
        virtual ~cRappelRope()
        {
            RemoveRopeSegments();
        }
        // RuffKing's name: CD2 0x826CB310 releases the segment pointers at +0x300 up to the first null.
        void RemoveRopeSegments();

    private:
        unsigned char m_unmodelled4[0x354 - 4];
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pRappeller;     // 0x354 (RuffKing's name)
        unsigned char m_unmodelled364[0x370 - 0x364];

        CD2_LAYOUT_CHECKS(cRappelRope,
            CD2_SIZE(cRappelRope, 0x370)
            CD2_OFFSET(cRappelRope, m_pRappeller, 0x354))
    };
}

#endif // VEHICLE_CRAPPELROPE_H
