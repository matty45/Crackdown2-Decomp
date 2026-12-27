// unknown::cInterestingObject: CD2 stand-in. Constructor 0x82453E98 initializes
// cScriptHost at +0, including its registered-class interface at +0x14, then its
// own fields at +0x1C..0x3C. The descriptor establishes size 0x40.
// Its StaticCreateClass is CD2 0x82454A88 (names the class "cInterestingObject"); derived classes register it as their parent.
// Its primary table 0x82101F84 has seven slots: cScriptHost's six (slot 1 its own 0x82453E88, returning the
// cInterestingObject script registrar) and slot 6, _purecall here, which CD2 registers through its vcall thunk
// (0x824556E8) as the script method "IsCharacterInRadius". The registered-class table 0x82101FA0 holds its own RetClass
// (0x82453E18) and IsA (0x82453E28). Its deleting destructor 0x82453F50 restores both tables and calls ~cScriptHost, and
// cStaticInterestingObject's destructor (0x82455A98) ends the same way: an inline destructor.
#ifndef UNKNOWN_CINTERESTINGOBJECT_H
#define UNKNOWN_CINTERESTINGOBJECT_H

#include "fun_runtime/class.h"
#include "fun_runtime/scripthost.h"

namespace CHARACTER
{
    class cCharacter;
}

namespace unknown
{
    class cInterestingObject : public Fun_Runtime::cScriptHost
    {
    public:
        // CD2 0x82453E98: out of line; the static object's constructor (0x82455940) and the dynamic one's (0x82454350)
        // call it with only this.
        cInterestingObject();
        virtual ~cInterestingObject() {}
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // Slot 6: the script method "IsCharacterInRadius" (the name is CD2's; the parameter names are ours). The
        // static object's override (0x82455F58) compares the squared distance to the character with the float.
        virtual bool IsCharacterInRadius(CHARACTER::cCharacter *pCharacter, float fRadiusSq) = 0;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;

        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcInterestingObjectClass;
        // Script methods (names from CD2's registration at 0x82454EA4..0x824552CC); each field is named after the
        // script method that reads or writes it.
        unsigned char RetBasicReaction();
        float RetMaximumDuration();
        float RetMinimumDuration();
        bool IsDangerous();
        void SetType(int);
        void SetMaxReactingChars(unsigned short);
        void IncrementReactingCharCount();
        void DecrementReactingCharCount();
        void SetBasicReaction(unsigned char);
        void SetMaximumDuration(float);
        void SetMinimumDuration(float);
        void SetPriority(unsigned char);
        void SetDangerous(bool);
    protected:
        // RetRange/SetRange (CD2 registers the folded getter 0x82C3BC40 and setter 0x82C3BB70, lfs/stfs at +0x1C).
        float m_fRange;
    private:
        int m_nType;
        // RetMaxDotProduct/SetMaxDotProduct (0x82453F40, 0x823EBD58) and RetBasicReactionProbability/
        // SetBasicReactionProbability (0x82452E48, 0x82408C50).
        float m_fMaxDotProduct;
        float m_fBasicReactionProbability;
        float m_fMaximumDuration;
        float m_fMinimumDuration;
        unsigned short m_nReactingCharCount;
        unsigned short m_nMaxReactingChars;
    protected:
        // RetID (0x82452E38). The static object takes it from InterestingObjectManager's counter at +0x23C and is
        // entry ID - 1 of the manager's static-object array.
        unsigned short m_nID;
    private:
        unsigned char m_eBasicReaction; // eBasicReactions
        unsigned char m_ePriority;      // eNotifyPriority
        bool m_bDangerous;
        unsigned char m_unmodelled3D[0x40 - 0x3D];
        CD2_LAYOUT_CHECKS(cInterestingObject,
            CD2_SIZE(cInterestingObject, 0x40)
            CD2_OFFSET(cInterestingObject, m_fRange, 0x1C)
            CD2_OFFSET(cInterestingObject, m_nType, 0x20)
            CD2_OFFSET(cInterestingObject, m_fMaxDotProduct, 0x24)
            CD2_OFFSET(cInterestingObject, m_fBasicReactionProbability, 0x28)
            CD2_OFFSET(cInterestingObject, m_fMaximumDuration, 0x2C)
            CD2_OFFSET(cInterestingObject, m_fMinimumDuration, 0x30)
            CD2_OFFSET(cInterestingObject, m_nReactingCharCount, 0x34)
            CD2_OFFSET(cInterestingObject, m_nMaxReactingChars, 0x36)
            CD2_OFFSET(cInterestingObject, m_nID, 0x38)
            CD2_OFFSET(cInterestingObject, m_eBasicReaction, 0x3A)
            CD2_OFFSET(cInterestingObject, m_ePriority, 0x3B)
            CD2_OFFSET(cInterestingObject, m_bDangerous, 0x3C))
    };
}

#endif // UNKNOWN_CINTERESTINGOBJECT_H
