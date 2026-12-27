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
// vehicle slot they share (cVehicle 328..338, cCar 491; both derived tables hold the same thunks there), the others the
// number of their own slot.
// Fields not modelled: the constructor zeroes +0x10, builds sixteen 16-byte objects at 0x50 (table 0x82155680, +0xC
// zeroed) and a member at 0x3030 (0x8269DD48); slots 10 and 11 read +0x3614 and write +0x3602 and +0x3614.
#ifndef UNKNOWN_CTRANSFORMING_H
#define UNKNOWN_CTRANSFORMING_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "fun_runtime/retval.h"

namespace PHYSICS { class cColData; }

namespace unknown
{
    // Transform data reached through this+0x14. CD2's ramp getters read floats at 0xAC + level*0x24
    // (0x826AB590/0x826AB5E8) and the truck's ram-explosion getter at (level+5)*0x24 (0x826B1C98); slot
    // 470 reads the signed-byte table at 0x1D6. The struct name and field names are ours.
    // The 4-byte slots of the transform table are also read one byte at a time by cTransformingCar::vf492
    // (0x826B0108: lbz at level*0x24 + 0xB8). The view exists so that read is typed; the name is ours.
    struct cLevelPart
    {
        unsigned char m_bFlag;
        unsigned char m_unmodelled[3];
    };

    struct cTransformData
    {
        union
        {
            struct
            {
                float m_aFloats[0x75];                  // 0x000: 0x24-byte-stride transform data
                unsigned char m_unmodelled1D4[0x1D6 - 0x1D4];
                signed char m_aExhaustActive[256];      // 0x1D6: indexed by exhaust part (slot 470)
            };
            struct
            {
                signed char m_aPartState[0x1D6];        // 0x000: same storage as the float table
                signed char m_aExhaustActiveView[256];  // 0x1D6: union view of m_aExhaustActive
            };
            struct
            {
                cLevelPart m_aLevelParts[0x75];         // 0x000: 4-byte view of the same slots
            };
        };
    };

    class cTransforming : public Fun_Runtime::cRegisteredClass
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 0x826AB3C0, out of line: the transforming car's and truck's destructors call it last. Not virtual: the
        // class's table has no destructor slot.
        ~cTransforming();
        // CD2 0x826A6AC8, non-virtual (not in the 19-slot table): clears the transform state and the sixteen part
        // links at +0x5C. The derived TermForReuse overrides call it before the vehicle base's TermForReuse.
        void TermForReuse();

        virtual const Fun_Runtime::cClass &RetClass() const;    // 0: 0x826AB2E8
        virtual bool IsA(const Fun_Runtime::cClass &) const;    // 1: 0x826AB2F8
        virtual void vf2();                                     // 2: 0x826A6998
        virtual Fun_Runtime::RetVal Term();                     // 3: 0x826A6C20 (returns Ret_OK)
        virtual void LeavePhysicalState();                      // 4: empty
        virtual unsigned char vf328();                          // 5: 0x826AB568 (reads +0x3600)
        virtual unsigned char vf329();                          // 6: 0x826AB570 (reads +0x3601)
        virtual unsigned char vf330();                          // 7: 0x826AB578 (reads +0x3602)
        virtual void vf8();                                     // 8: 0x826AB448
        virtual float vf331();                                  // 9: 0x826AB580 (reads +0x3608)
        virtual short vf332();                                  // 10: 0x826B1C68 (reads +0x3614)
        virtual void vf335(int);                                // 11: 0x826B1C78 (writes +0x3602/+0x3614)
        virtual void vf336();                                   // 12: 0x8288FB78
        virtual unsigned char vf337();                          // 13: 0x826AB588 (reads +0x3605)
        virtual void vf338();                                   // 14: 0x826A6D78
        virtual void vf15();                                    // 15: empty
        virtual void vf16();                                    // 16: empty
        virtual void vf17();                                    // 17: empty
        virtual void vf491();                                   // 18: 0x8288FB78

    protected:
        // The named fields below are described only by CD2's offsets; the names are ours. 0x3C is a 4-byte
        // array indexed by cTransformingCar's/ cTransformingTruck's vehicle-slot code; 0x3600..0x3614 are the
        // bytes and float the transform virtuals read and write.
        unsigned char m_unmodelled4[0x14 - 0x4];
        cTransformData *m_pTransformData;               // 0x14
        unsigned char m_unmodelled18[0x3C - 0x18];
        PHYSICS::cColData *m_apColData[5];
        unsigned char m_unmodelled50[0x3600 - 0x50];
        unsigned char m_b3600;
        unsigned char m_b3601;
        unsigned char m_b3602;
        unsigned char m_unmodelled3603[0x3605 - 0x3603];
        unsigned char m_b3605;
        unsigned char m_b3606;
        unsigned char m_unmodelled3607[0x3608 - 0x3607];
        float m_f3608;
        unsigned char m_unmodelled360C[0x3614 - 0x360C];
        int m_n3614;
        unsigned char m_unmodelled3618[0x3631 - 0x3618];
        unsigned char m_b3631;                                  // 0x3631: cTransformingCar slot 339 stores it
        unsigned char m_unmodelled3632[0x3640 - 0x3632];

        CD2_LAYOUT_CHECKS(cTransforming,
            CD2_SIZE(cTransforming, 0x3640)
            CD2_OFFSET(cTransforming, m_pTransformData, 0x14)
            CD2_OFFSET(cTransforming, m_apColData, 0x3C)
            CD2_OFFSET(cTransforming, m_b3600, 0x3600)
            CD2_OFFSET(cTransforming, m_b3601, 0x3601)
            CD2_OFFSET(cTransforming, m_b3602, 0x3602)
            CD2_OFFSET(cTransforming, m_b3605, 0x3605)
            CD2_OFFSET(cTransforming, m_b3606, 0x3606)
            CD2_OFFSET(cTransforming, m_f3608, 0x3608)
            CD2_OFFSET(cTransforming, m_n3614, 0x3614)
            CD2_OFFSET(cTransforming, m_b3631, 0x3631))
    };
}

#endif // UNKNOWN_CTRANSFORMING_H
