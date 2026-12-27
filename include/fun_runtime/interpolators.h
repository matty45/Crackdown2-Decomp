// Fun_Runtime interpolation curves: Burn's Fundamental/Interpolators.h, with its names.
#ifndef FUN_RUNTIME_INTERPOLATORS_H
#define FUN_RUNTIME_INTERPOLATORS_H

namespace Fun_Runtime
{
    enum eInterpType
    {
        eInterp_Linear = 0,
        eInterp_Squared,
        eInterp_Smooth,
        eInterp_EaseIn,
        eInterp_EaseOut,
        eInterp_Sin,
        eInterp_Pulse,
        eInterp_Num,
    };

    // CD2 0x82390BF0: the curve's value at T, both from 0 to 1.
    float TimeInterp(float T, eInterpType eInterp);
}

#endif // FUN_RUNTIME_INTERPOLATORS_H
