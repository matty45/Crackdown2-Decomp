// Activity::cActivityVolume (Crackdown 2): STAND-IN for the class statics only (StaticCreateClass 0x823D59F8, from its registrars in CD2's
// initializer run); RuffKing names the class in cActivityVolume.obj. No virtuals are modelled yet. The two fields are those
// cNonGameBase reads (0x82653FC8, 0x82654070).
#ifndef ACTIVITY_CACTIVITYVOLUME_H
#define ACTIVITY_CACTIVITYVOLUME_H

#include "cd2/layout.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"

namespace Activity
{
    class cActivityVolume
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcActivityVolumeClass;
        // RuffKing's enum.
        enum eAVFlags
        {
            eAVF_ACTIVE = 1,
            eAVF_VALID = 2,
        };
        // RuffKing's accessor name; the bit that stands for this volume in an object's flags.
        int RetAVID() const { return m_nAVID; }
        // Name ours.
        bool HasFlags(unsigned char nFlags) const { return (m_nFlags & nFlags) != 0; }

    private:
        unsigned char m_unknown0[0x14];
        int m_nAVID;                        // 0x14 (RuffKing's name; a byte at +0x75 there)
        unsigned char m_unknown18[0x7D - 0x18];
        unsigned char m_nFlags;             // 0x7D (RuffKing's name; beside the ID there)

        CD2_LAYOUT_CHECKS(cActivityVolume,
            CD2_OFFSET(cActivityVolume, m_nAVID, 0x14)
            CD2_OFFSET(cActivityVolume, m_nFlags, 0x7D))
    };
}

#endif // ACTIVITY_CACTIVITYVOLUME_H
