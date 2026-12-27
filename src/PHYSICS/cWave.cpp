// src/PHYSICS/cWave.cpp
//
// RuffKing cWave.obj (Libraries/Shared/Physics/cWave.cpp). Only Setup, which the water profile needs in its link, is here;
// config/splits.txt says why it has no text range.

#include "fun_runtime/class.h"
#include "fun_runtime/maths.h"
#include "PHYSICS/cWave.h"

namespace PHYSICS
{
    float cWave::m_fTimePeriod;
    float cWave::m_fPosTimePeriod;
    float cWave::m_fFrequencyMultiplier;

    void cWave::Setup(cWaterCinfo &Info)
    {
        m_fTimePeriod = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_fPosTimePeriod = Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0;
        m_fFrequencyMultiplier = Pi2 * Info.fWaveFrequency;
    }
}
