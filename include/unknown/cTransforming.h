// unknown::cTransforming (Crackdown 2): STAND-IN. The first base of cTransformingCar and cTransformingTruck: their
// constructors (0x822D32E0, 0x826B1D98) call its constructor (0x826AB358) on the object itself and build the vehicle
// base after it, at 0x3640 (the truck's placement factory 0x826B1C00 returns its CAttributeHandler there), so the
// class is 0x3640 bytes. Its StaticCreateClass is CD2 0x826A68F8 (names the class "cTransforming"); derived classes
// register it as their parent.
//
// Its constructor calls no base constructor and stores one table, 0x82133A90 (19 slots), whose slots 0 and 1 are its
// RetClass and IsA (0x826AB2E8, 0x826AB2F8), as cMissionBase's are after its cRegisteredClass base. Where a derived
// class's vehicle-side table holds an adjustor thunk to one of these slots, the two bases' virtuals share a name:
// slot 3 is Term (cNonGameBase slot 6) and slot 4 LeavePhysicalState (slot 27); the vfN slots carry the name of the
// vehicle slot they share (cVehicle 330..338, cCar 491), the others the number of their own slot.
// Fields not modelled: the constructor zeroes +0x10, builds sixteen 16-byte objects at 0x50 (table 0x82155680, +0xC
// zeroed) and a member at 0x3030 (0x8269DD48); slots 10 and 11 read +0x3614 and write +0x3602 and +0x3614.
#ifndef UNKNOWN_CTRANSFORMING_H
#define UNKNOWN_CTRANSFORMING_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/retval.h"

namespace unknown
{
    class cTransforming : public Fun_Runtime::cRegisteredClass
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();

        virtual const Fun_Runtime::cClass &RetClass() const;    // 0: 0x826AB2E8
        virtual bool IsA(const Fun_Runtime::cClass &) const;    // 1: 0x826AB2F8
        virtual void vf2();                                     // 2: 0x826A6998
        virtual Fun_Runtime::RetVal Term();                     // 3: 0x826A6C20 (returns Ret_OK)
        virtual void LeavePhysicalState();                      // 4: empty
        virtual void vf5();                                     // 5: 0x826AB568
        virtual void vf6();                                     // 6: 0x826AB570
        virtual void vf330();                                   // 7: 0x826AB578
        virtual void vf8();                                     // 8: 0x826AB448
        virtual void vf331();                                   // 9: 0x826AB580
        virtual void vf332();                                   // 10: 0x826B1C68
        virtual void vf11();                                    // 11: 0x826B1C78
        virtual void vf336();                                   // 12: 0x8288FB78
        virtual void vf337();                                   // 13: 0x826AB588
        virtual void vf338();                                   // 14: 0x826A6D78
        virtual void vf15();                                    // 15: empty
        virtual void vf16();                                    // 16: empty
        virtual void vf17();                                    // 17: empty
        virtual void vf491();                                   // 18: 0x8288FB78

    private:
        unsigned char m_unmodelled4[0x3640 - 0x4];

        CD2_LAYOUT_CHECKS(cTransforming,
            CD2_SIZE(cTransforming, 0x3640))
    };
}

#endif // UNKNOWN_CTRANSFORMING_H
