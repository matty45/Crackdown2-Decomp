// unknown::cTransformingTruck (Crackdown 2): STAND-IN. StaticCreateClass (0x826B1D00) builds cClass(0x15,
// "cTransformingTruck", 0x69E0); 0x69E0 is the size its registrar gives. Its inheritance registrars (0x82FE75D8,
// 0x82FE7640) name cTruck and cTransforming as its parents. Its constructor (0x826B1D98) builds cTransforming at 0
// (table 0x82133CA0) and cTruck at 0x3640 (table 0x82133CF0), then its own fields from 0x68D0 (not modelled).
#ifndef UNKNOWN_CTRANSFORMINGTRUCK_H
#define UNKNOWN_CTRANSFORMINGTRUCK_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "unknown/cTransforming.h"
#include "Vehicle/cTruck.h"

namespace unknown
{
    class cTransformingTruck : public cTransforming, public Vehicle::cTruck
    {
    public:
        // CD2 0x826B1D98; the placement factory (0x826B1C00) forwards only this.
        cTransformingTruck();
        // CD2 0x826B1BF0: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x826B1AE8 / 0x826B1AF8: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 spawning initializer 0x82FE76F8 names placement factory 0x826b1c00.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcTransformingTruckClass;
        static Fun_Runtime::cClass &StaticCreateClass();

        // Vehicle-side table 0x82133CF0: slots holding an address cTruck's table (0x8201C850) does not.
        virtual void Slot13();                                  // 13: 0x826B2318
        virtual void vf340();                                   // 340: 0x826B1C40

    private:
        unsigned char m_unmodelled68D0[0x69E0 - 0x68D0];

        CD2_LAYOUT_CHECKS(cTransformingTruck,
            CD2_SIZE(cTransformingTruck, 0x69E0))
    };
}

#endif // UNKNOWN_CTRANSFORMINGTRUCK_H
