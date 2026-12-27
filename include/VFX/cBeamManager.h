// VFX::cBeamManager (Crackdown 2), 0x3C bytes. RuffKing (cBeam.h) derives it from GDb::cDebugPageHandler with inline
// RetClass/IsA; CD2 keeps RetClass (0x82802398) and IsA (0x828023A8) in cBeam.obj's range as slots 0/1 of table
// 0x82155350, reading the class pointer at 0x838FF844 (initializer 0x8300BAE0). The members are RuffKing's, at the
// offsets CD2's constructor (0x821F0640) stores them.
#ifndef VFX_CBEAMMANAGER_H
#define VFX_CBEAMMANAGER_H

#include "fun_runtime/class.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/allocator.h"
#include "fun_runtime/vector.h"
#include "cd2/layout.h"
#include <xtl.h>

namespace VFX
{
    class cBeam;
    class cShader;

    class cBeamManager : public GDb::cDebugPageHandler
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcBeamManagerClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x821F0640, called when the game starts up (0x825D21A4).
        cBeamManager();

    private:
        // CD2 0x82803398 (name ours).
        void InitVertexDecl();

        typedef Fun_Runtime::cVector<cBeam *> cBeamVec;
        cBeamVec m_vBeams;                      // 0x4
        cBeamVec m_vActiveBeams;                // 0x14
        cShader *m_pBeamShader;                 // 0x24
        D3DVertexDeclaration *m_pVertexDecl;    // 0x28 (ours; RuffKing has none)
        D3DTexture *m_pBeamTexture;             // 0x2C
        D3DTexture *m_pSpotTexture;             // 0x30
        D3DTexture *m_pPulseTexture;            // 0x34
        unsigned int m_nTotalNumPulses;         // 0x38

        CD2_LAYOUT_CHECKS(cBeamManager,
            CD2_SIZE(cBeamManager, 0x3C)
            CD2_OFFSET(cBeamManager, m_vActiveBeams, 0x14)
            CD2_OFFSET(cBeamManager, m_pBeamShader, 0x24)
            CD2_OFFSET(cBeamManager, m_pBeamTexture, 0x2C)
            CD2_OFFSET(cBeamManager, m_nTotalNumPulses, 0x38))
    };

    // CD2 0x8380152C (RuffKing's name).
    extern cBeamManager *g_pBeamManager;
}

#endif // VFX_CBEAMMANAGER_H
