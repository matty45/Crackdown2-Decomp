#ifndef CHARACTER_cGlobalControlsProfile_H
#define CHARACTER_cGlobalControlsProfile_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "fun_runtime/interpolators.h"

namespace CHARACTER
{
    class cGlobalControlsProfile : public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
    public:
        // Out of line: CD2 0x825587D0 (MakeNew calls it).
        cGlobalControlsProfile();

    private:
        unsigned char m_unmodelled18[0xDC - 0x18];

    public:
        // RuffKing's and Burn's name, at the same offset: the stick's response curve, for each of the three sets of controls.
        // CD2's HandleControls functions (0x8223F520, 0x8224FF60) index it and pass the value to TimeInterp.
        Fun_Runtime::eInterpType m_eCurveFunc[3];   // 0xDC

    private:
        unsigned char m_unmodelledE8[0x18C - 0xE8];

        CD2_LAYOUT_CHECKS(cGlobalControlsProfile, CD2_SIZE(cGlobalControlsProfile, 0x18C)
            CD2_OFFSET(cGlobalControlsProfile, m_eCurveFunc, 0xDC))

    };

    // CD2 0x83800AD0 (the constructor 0x825587D0 sets it); RuffKing's name.
    extern cGlobalControlsProfile *g_pGlobalControlsProfile;
}

#endif
