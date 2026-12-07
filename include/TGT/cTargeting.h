// TGT::cTargeting (Crackdown 2): STAND-IN. The base of the targeting classes a character points at through
// CHARACTER::cCharacter::m_pTargeting. Layout from RuffKing (8 bytes: the vptr, then m_pOwner); its vtable (over 40
// slots in RuffKing) is modelled through CD2 slot 23 only. The script-named cCharacterInterface::RetVehicleTarget
// (0x8254E958) calls that slot; the preceding names/signatures remain unrecovered.
#ifndef TGT_CTARGETING_H
#define TGT_CTARGETING_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"

namespace CHARACTER { class cCharacter; }
namespace Fun_Runtime { class cScriptHost; }
class cGameBase;

namespace TGT
{
    class cTargeting
    {
    public:
        virtual void Slot0();
        virtual void Slot1();
        virtual void Slot2();
        virtual void Slot3();
        // CD2's cAiTargeting (table 0x82147B98) forwards both to its owner's target info: slot 4 (0x82778360) to the
        // info's slot 19, which returns the object of its slot 20 adjusted to that object's cScriptHost (+0x1C), and
        // slot 5 (0x82778398) to the info's slot 20 itself. Slot 5 is RuffKing's RetTarget (its slot 4, cAiTargeting's
        // forwarding to the info's RetTarget); the name of slot 4 is ours.
        virtual Fun_Runtime::cScriptHost *RetTargetScriptHost();
        virtual cGameBase *RetTarget();
        virtual void Slot6();
        // CD2 slots 7 and 8 return a Vec3 through the hidden result pointer; 0x827238F8 calls them for the focused
        // point (with a sub-target id) and the centre position. Names follow RuffKing's neighbours.
        virtual Fun_Runtime::Vec3 vf7(unsigned char &nSubTarget);
        virtual Fun_Runtime::Vec3 vf8();
        virtual void Slot9();
        virtual void Slot10();
        virtual void Slot11();
        virtual void Slot12();
        virtual void Slot13();
        virtual void Slot14();
        virtual void Slot15();
        virtual void Slot16();
        virtual void Slot17();
        virtual void Slot18();
        virtual void Slot19();
        virtual void Slot20();
        virtual void Slot21();
        virtual void Slot22();
        virtual cGameBase *RetVehicleTarget();
        // CD2 0x827238F8 reaches slots 29, 38 and 39; the reference's slot order differs, so they stay unnamed.
        virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28();
        virtual unsigned char vf29();
        virtual void vf30(); virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34();
        virtual void vf35(); virtual void vf36(); virtual void vf37();
        virtual bool vf38();
        virtual bool vf39();
    protected:
        CHARACTER::cCharacter *m_pOwner;

    public:
        CD2_LAYOUT_CHECKS(cTargeting,
            CD2_SIZE(cTargeting, 0x8)
            CD2_OFFSET(cTargeting, m_pOwner, 0x4))
    };
}

#endif // TGT_CTARGETING_H
