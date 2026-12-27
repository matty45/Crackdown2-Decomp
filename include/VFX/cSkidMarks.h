#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cSkidMarks (Crackdown 2): STAND-IN. Base cNonGameBase, as in RuffKing's header; RetClassName (0x827B7AD8) is slot
// 11 of the vtable at 0x82009148, as cNonGameBase's RetClassName. The member names are RuffKing's unless they say so; the
// offsets are CD2's (GetTextureID 0x827B8150, InitTextureBuffer 0x8239A148, InitShaders 0x827B8288).
#ifndef VFX_CSKIDMARKS_H
#define VFX_CSKIDMARKS_H

#include <xtl.h>
#include "gom/non_game_base.h"
#include "fun_runtime/map.h"
#include "fun_runtime/string.h"

namespace VFX
{
    class cShader;
    struct SkidMarkVertex;

    class cSkidMarks : public cNonGameBase
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcSkidMarksClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x827B7A20 / 0x827B7A30: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
    public:
        // Out of line: CD2 0x827B7BC8 (MakeNew calls it).
        cSkidMarks();

    private:
        // CD2 0x827B8288 (the constructor calls it).
        void InitShaders();
        // CD2 0x827B8150: the number a texture is registered under; it loads the texture the first time.
        static unsigned int GetTextureID(const char *name);
        // CD2 0x8239A148.
        void InitTextureBuffer(unsigned int texture);

        static const unsigned int msc_MaxSkidMarkTextures = 8;
        typedef Fun_Runtime::cMap<Fun_Runtime::cString, unsigned int> cTextureMap;

        unsigned char m_unmodelled7C[0xA0 - 0x7C];
        SkidMarkVertex *m_pVertices;            // 0xA0
        D3DVertexDeclaration *m_pVertexDecl;    // 0xA4 (ours)
        unsigned char m_unmodelledA8[0xC8 - 0xA8];
        cShader *m_pShader;                     // 0xC8
        unsigned char m_unmodelledCC[0x2CC - 0xCC];

        static D3DTexture *ms_pTextures[msc_MaxSkidMarkTextures];   // CD2 0x8378B580
        static unsigned int ms_NumTextures;                         // CD2 0x83801214
        static cTextureMap ms_TextureMap;                           // CD2 0x838F671C

        CD2_LAYOUT_CHECKS(cSkidMarks, CD2_SIZE(cSkidMarks, 0x2CC)
            CD2_OFFSET(cSkidMarks, m_pVertices, 0xA0)
            CD2_OFFSET(cSkidMarks, m_pVertexDecl, 0xA4)
            CD2_OFFSET(cSkidMarks, m_pShader, 0xC8))

    };

    extern cSkidMarks *g_pSkidMarks;    // CD2 0x83801218; set by the constructor
}

#endif // VFX_CSKIDMARKS_H
