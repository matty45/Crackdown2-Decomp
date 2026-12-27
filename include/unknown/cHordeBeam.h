// unknown::cHordeBeam: the beam a horde game mode stands at an objective. Not in RuffKing; the layout and the bases are CD2's:
// the constructor (0x82867970) builds CAttributeHandler and the GUID handler at 0x18, HandleAttributes (0x82867BB8) reads
// the system commands' matrix and its own three commands. The member names are ours, after their use when the beam is
// started (0x82867E48): that function scales the effect's matrix by the radius across and by ten times the height upwards,
// and registers the object once.
#ifndef unknown_cHordeBeam_H
#define unknown_cHordeBeam_H

#include "cd2/layout.h"
#include "editor/guid_event_handler.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/vec3.h"
#include "rws/attributes.h"
#include "rws/systemcommands.h"

namespace VFX { class cParticleEffectInstance; }

namespace unknown
{
    class cHordeBeam : public RWS::CSystemCommands, public RWS::CAttributeHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // Out of line: CD2 0x82867970 (MakeNew calls it with the packet).
        cHordeBeam(const RWS::CAttributePacket &packet);
        virtual ~cHordeBeam();
        virtual void HandleAttributes(const RWS::CAttributePacket &packet);
        virtual const char *RetClassName() const;

    private:
        // The order of the attribute's values; the names are ours.
        enum eBeamType
        {
            BEAM_TYPE_3 = 0,
            BEAM_TYPE_1 = 1,
            BEAM_TYPE_2 = 2,
            BEAM_TYPE_2_ALTERNATE = 3,
            BEAM_TYPE_NONE = 4
        };

        Editor::
cGUIDEventHandler<cHordeBeam> m_EventHandler;   // 0x18

        eBeamType m_eBeamType;                                  // 0x2C
        bool m_bActive;                                         // 0x30
        float m_fRadius;                                        // 0x34
        float m_fHeight;                                        // 0x38
        VFX::cParticleEffectInstance *m_pEffectInstance;        // 0x3C
        Fun_Runtime::Mtx m_Transform;                           // 0x40
        Fun_Runtime::Vec3 m_vPosition;                          // 0x80
        int m_nEffectId;                                        // 0x90
        bool m_bRegistered;                                     // 0x94

        CD2_LAYOUT_CHECKS(cHordeBeam,
            CD2_SIZE(cHordeBeam, 0xA0)
            CD2_OFFSET(cHordeBeam, m_EventHandler, 0x18)
            CD2_OFFSET(cHordeBeam, m_eBeamType, 0x2C)
            CD2_OFFSET(cHordeBeam, m_pEffectInstance, 0x3C)
            CD2_OFFSET(cHordeBeam, m_Transform, 0x40)
            CD2_OFFSET(cHordeBeam, m_vPosition, 0x80)
            CD2_OFFSET(cHordeBeam, m_nEffectId, 0x90)
            CD2_OFFSET(cHordeBeam, m_bRegistered, 0x94))
    };
}

#endif
