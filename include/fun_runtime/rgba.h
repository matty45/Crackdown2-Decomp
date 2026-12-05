// Fun_Runtime::RGBA, from RuffKing's PDB (exported.h): four colour bytes with
// user-declared constructors, 4 bytes. CD2's prototype aggregate getters return
// it by value through a hidden pointer, copying one word.
#ifndef FUN_RUNTIME_RGBA_H
#define FUN_RUNTIME_RGBA_H

#include "cd2/layout.h"

namespace Fun_Runtime
{
    struct RGBA
    {
        // CD2 copies this aggregate as one word, so the representation includes a
        // 4-byte scalar member (RuffKing's VFX::RGBA uses the same shape).
        union
        {
            struct
            {
                unsigned char red;
                unsigned char green;
                unsigned char blue;
                unsigned char alpha;
            };
            unsigned int Data;
        };

        RGBA(unsigned char, unsigned char, unsigned char, unsigned char);
        // Inline empty: the prototype constructor default-constructs three of these, and CD2
        // emits no call there. Declaring it keeps the non-trivial return (hidden pointer).
        RGBA() {}
        unsigned char GetRed() const;
        unsigned char GetGreen() const;
        unsigned char GetBlue() const;
        unsigned char GetAlpha() const;
        void SetRed(unsigned char);
        void SetGreen(unsigned char);
        void SetBlue(unsigned char);
        void SetAlpha(unsigned char);

        CD2_LAYOUT_CHECKS(RGBA,
            CD2_SIZE(RGBA, 0x4)
            CD2_OFFSET(RGBA, red, 0x0)
            CD2_OFFSET(RGBA, green, 0x1)
            CD2_OFFSET(RGBA, blue, 0x2)
            CD2_OFFSET(RGBA, alpha, 0x3))
    };

    // Fun_Runtime::RGBAReal, from RuffKing's PDB: four floats, 16 bytes. CD2's cGlobalLight::SetColour
    // (0x827FB730) builds one at 1/255 scale and passes it twice, each in two registers, to the afterlight's
    // virtual SetColour.
    struct RGBAReal
    {
        float red;
        float green;
        float blue;
        float alpha;

        CD2_LAYOUT_CHECKS(RGBAReal,
            CD2_SIZE(RGBAReal, 0x10))
    };
}

#endif
