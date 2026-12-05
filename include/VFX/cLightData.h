#ifndef VFX_cLightData_H
#define VFX_cLightData_H

#include "cd2/layout.h"
#include "rws/attributes.h"
#include "fun_runtime/string.h"
#include "fun_runtime/rgba.h"

namespace VFX
{
    class cLightData : public RWS::CAttributeHandler
    {
    public:
        friend class cGlobalLightManager;
        friend class cGlobalLight;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
    public:
        // Out of line: CD2 0x82800828 (MakeNew calls it).
        cLightData();
        // CD2 0x82800768, called by the deleting wrapper 0x828007D8; it frees m_sName.
        virtual ~cLightData();

    private:
        Fun_Runtime::cString m_sName;                 // 0x18 (RuffKing name and type)
        unsigned char m_unmodelled34[0x48 - 0x34];
        // RuffKing's m_bPulse; CD2 0x827FB598 (SetMode) reads it to choose the random pulse scale.
        bool m_bPulse;                                // 0x48
        unsigned char m_unmodelled49[0x14C - 0x49];
        // RuffKing's afterlight colours; CD2 0x827FB3F8 (SetAlphaPercent) copies and scales every component.
        Fun_Runtime::RGBAReal m_InscatterColor;       // 0x14C
        Fun_Runtime::RGBAReal m_DiffuseColor;         // 0x15C
        // RuffKing's m_Mode; CD2's cGlobalLightManager::TermAfterLight (0x827FC270) switches on this byte to pick
        // the concrete afterlight's free function.
        char m_Mode;                                  // 0x16C
        unsigned char m_unmodelled16D[0x1A0 - 0x16D];

        // CD2: cLightData's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x82800990
        virtual bool HandleDataInNewDesignBuild(); // 9: 0x8288FB78
    private:
        CD2_LAYOUT_CHECKS(cLightData,
            CD2_SIZE(cLightData, 0x1A0)
            CD2_OFFSET(cLightData, m_sName, 0x18)
            CD2_OFFSET(cLightData, m_bPulse, 0x48)
            CD2_OFFSET(cLightData, m_InscatterColor, 0x14C)
            CD2_OFFSET(cLightData, m_DiffuseColor, 0x15C)
            CD2_OFFSET(cLightData, m_Mode, 0x16C))

    };
}

#endif
