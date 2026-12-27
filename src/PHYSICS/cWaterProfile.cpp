// src/PHYSICS/cWaterProfile.cpp
//
// Class: cWaterProfile (namespace: PHYSICS). Set up automatically: no function is matched yet. The address range and
// the evidence for it are in config/splits.txt; RuffKing's object for it is cWaterProfile.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/Physics/cWaterProfile.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/PHYSICS/cWaterProfile.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "PHYSICS/cWaterProfile.h"
#include "PHYSICS/cWave.h"
#include "rw/rwmem.h"
#include "cd2/memory.h"

namespace PHYSICS
{
    cWaterCinfo cWaterProfile::m_WaterInfo;

    const char *cWaterProfile::RetClassName() const
    {
        return "cWaterProfile";
    }

    Fun_Runtime::cClass &cWaterProfile::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cWaterProfileClass = new Fun_Runtime::cClass(0x5FF, "cWaterProfile", 0x7C);
        return *cWaterProfileClass;
    }

    const Fun_Runtime::cClass *cWaterProfile::ms_pcWaterProfileClass = &cWaterProfile::StaticCreateClass();

    const Fun_Runtime::cClass &cWaterProfile::RetClass() const
    {
        return *ms_pcWaterProfileClass;
    }

    bool cWaterProfile::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcWaterProfileClass->IsA(c);
    }

    RWS::CAttributeHandler *cWaterProfile::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cWaterProfile(packet);
    }

    void cWaterProfile::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        cNonGameBase::HandleAttributes(packet);

        for (RWS::CAttributeCommandIterator it(packet, "cWaterProfile"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_WATER_LEVEL:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaterLevel = value;
                }
                break;
            case CMD_WAVE_AMPLITUDE:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaveAmplitude = value * 0.5f;
                }
                break;
            case CMD_WAVE_FREQUENCY:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaveFrequency = value;
                }
                break;
            case CMD_WAVE_LENGTH:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaveLength = value;
                }
                break;
            case CMD_WAVE_GRADIENT:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaveGradient = value * 0.01f;
                }
                break;
            case CMD_WATER_LINEAR_DAMPING:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaterLinearDamping = value;
                }
                break;
            case CMD_WATER_ANGULAR_DAMPING:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaterAngularDamping = value;
                }
                break;
            case CMD_WATER_FWD_LINEAR_DAMPING:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fWaterLinearFwdDamping = value;
                }
                break;
            case CMD_USING_BUOYANCY:
                m_WaterInfo.bUsingBuoyancy = true;
                break;
            case CMD_GROUND_LEVEL:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fGroundLevel = value;
                }
                break;
            case CMD_MAX_HEIGHT_LEVEL:
                {
                    float value = it->GetAs_float();
                    RwMemNative32(&value, sizeof(value));
                    m_WaterInfo.fMaxHeightLevel = value;
                }
                break;
            }
        }
        cWave::Setup(m_WaterInfo);
    }

    static RWS::CClassFactory::CRegistrar cWaterProfileRegistrar(
        "cWaterProfile", cWaterProfile::MakeNew, 0x7C, false);

    // CD2 0x82FE2670: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cWaterProfilecNonGameBaseInheritRegistrar(
        PHYSICS::cWaterProfile::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x82FE26D8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cWaterProfilecDebugPageHandlerInheritRegistrar(
        PHYSICS::cWaterProfile::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());
}
