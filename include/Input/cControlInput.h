// Input::cControlInput (Crackdown 2): STAND-IN interface prefix. The class and its method names are RuffKing's and
// Burn's. CD2 orders the slots differently: cSucknBlowGun::TickUpdate (0x82635DF0) tests slot 0's bool result while the
// fire action is held, and 0x826E5B18 multiplies slot 3's float. Slot 1 returns the input as a signed byte: cGrappler's
// TickBoltAttached (0x82632BD8) sign-extends its result and compares it with 32 and -32; the name is ours, after the
// reference's RetAs_Int32. Slot 2 is not identified.
#ifndef INPUT_CCONTROLINPUT_H
#define INPUT_CCONTROLINPUT_H

namespace Input
{
    class cControlInput
    {
    public:
        virtual bool HasInput() const;
        virtual signed char RetAs_Int8() const;
        virtual void vf2() const;
        virtual float RetAs_Real32() const;
    };
}

#endif // INPUT_CCONTROLINPUT_H
