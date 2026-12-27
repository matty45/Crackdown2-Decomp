// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "rw/rwmem.h"
#include "VFX/cParticleEffectInstance.h"
#include "VFX/cParticleEffectManager.h"
#include "unknown/cHordeBeam.h"
#include "cd2/memory.h"

namespace unknown
{
    const char *cHordeBeam::RetClassName() const
    {
        return "cHordeBeam";
    }

    static RWS::CClassFactory::CRegistrar cHordeBeamRegistrar(
        "cHordeBeam", cHordeBeam::MakeNew, 0xa0, false);

    // CD2 0x82867908: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cHordeBeam::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHordeBeam(packet);
    }

    // CD2 0x82867970.
    cHordeBeam::cHordeBeam(const RWS::CAttributePacket &packet)
        : m_eBeamType(BEAM_TYPE_3), m_bActive(false), m_fRadius(1.0f), m_fHeight(2.0f), m_pEffectInstance(0),
          m_bRegistered(false)

    {
        m_EventHandler.Register(this, packet.GetInstanceId());
    }

    // CD2 0x82867B10. The test in front of the macro's own: see TERMINATE_PARTICLE_EFFECT.
    cHordeBeam::~cHordeBeam()
    {
        if (m_pEffectInstance)
        {
            TERMINATE_PARTICLE_EFFECT(m_pEffectInstance);
        }
    }


    // CD2 0x82867BB8.
    void cHordeBeam::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        for (RWS::CAttributeCommandIterator it(packet, RWS::CSystemCommands::pCSystemCommandsClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_LoadMatrix:
                m_Transform = it->GetAs_Mtx();
                m_vPosition = m_Transform.GetPos();
                break;
            }
        }
        for (RWS::CAttributeCommandIterator it(packet, "cHordeBeam"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 2:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fHeight = mem; }
                break;
            case 1:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fRadius = mem; }
                break;
            case 0:
                switch (rwSwap32(it->GetAs_UInt32()))
                {
                case 0:
                    m_eBeamType = BEAM_TYPE_3;
                    m_nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXBZ002_DelugeBeacon3");
                    break;
                case 1:
                    m_eBeamType = BEAM_TYPE_1;
                    m_nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXBZ002_DelugeBeacon1");
                    break;
                case 2:
                    m_eBeamType = BEAM_TYPE_2;
                    m_nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXBZ002_DelugeBeacon2");
                    break;
                case 3:
                    m_eBeamType = BEAM_TYPE_2_ALTERNATE;
                    m_nEffectId = VFX::g_pParticleEffectManager->RetEffectId("SFXBZ002_DelugeBeacon2");
                    break;
                case 4:
                    m_eBeamType = BEAM_TYPE_NONE;
                    m_nEffectId = -1;
                    break;
                }
                break;
            }
        }
    }
}
