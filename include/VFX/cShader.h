// VFX::cShader: STAND-IN, 0x64 bytes in CD2. RuffKing's class of this name (cShader.h) is a later, smaller one without the
// RenderWare shader; the member names are its where it has them, the offsets are CD2's. The constructor is expanded in the
// 200 shader constructors (its one copy out of line is in 0x823BFBD8), the destructor is 0x827B0030. The base's table
// (0x8214E548) has 12 slots, four of them pure; RuffKing's names for them do not fit, so theirs are ours.
#ifndef VFX_CSHADER_H
#define VFX_CSHADER_H
#include <xtl.h>
#include <d3dx9.h>
#include "cd2/layout.h"
#include "rw/graphics/shader.h"
namespace VFX
{
    // The renderer's callbacks by shader ID, CD2 0x837747D0 (names and type ours: its other writers, 0x82767D70 to
    // 0x8276AD50, store the addresses of functions).
    typedef void (*tShaderDrawCallback)();
    extern tShaderDrawCallback g_aShaderDrawCallbacks[];

    // CD2 0x82B86BE0: strstr that ignores the case of the letters, called only by cShader::ReloadShader. The name is
    // that of RuffKing's and Burn's cShader.cpp (static there); its code is outside this object's range and not written.
    const char *stristr(const char *text, const char *sub);

    class cShader
    {
    public:
        cShader()
        {
            Register();
            m_pVertexShader = 0;
            m_pPixelShader = 0;
            m_word4C = 0;
            m_szFileName = 0;
            m_szVSEntry = 0;
            m_szPSEntry = 0;
            m_szDefines = 0;
        }
        virtual ~cShader();
        // The callback Initialise installs in the RenderWare shader.
        virtual rw::graphics::Shader::DispatchCallback GetDispatchCallback() const = 0;
        // Called by the dispatch callback before it sets the two shaders.
        virtual void SetConstants(unsigned int flags) = 0;
        virtual unsigned int vf3() const = 0;
        virtual bool vf4() const = 0;
        // The flags the two shaders are compiled with.
        virtual unsigned int GetVSFlags() const { return 0; }
        virtual unsigned int GetPSFlags() const { return 0; }
        // Whether the renderer draws with the shader through callbacks: Initialise then calls slot 10 and records what slot
        // 11 returns under the shader's ID.
        virtual bool UsesDrawCallback() const { return false; }
        virtual void vf8() {}
        virtual void vf9() {}
        virtual int vf10() { return 0; }
        virtual tShaderDrawCallback GetDrawCallback() const { return 0; }
        // CD2 0x8224F3C8 and 0x827B01D8: "A;B=C" as macros A and B=C, with an empty one after them, and their release.
        static unsigned int ParseDefines(const char *defines, D3DXMACRO *macro, unsigned int max_macro);
        static void DestroyDefines(D3DXMACRO *macro, unsigned int max_macro);
        // Burn's and RuffKing's name (there a virtual): compiles the shader again, or takes the prebuilt one back.
        void Reload(bool revert)
        {
            CompileShaders(m_szFileName, m_szVSEntry, m_szPSEntry, &m_pVertexShader, &m_VertexShaderIdentifier,
                &m_pPixelShader, &m_PixelShaderIdentifier, revert);
        }
        D3DVertexShader *GetVertexShader() const { return m_pVertexShader; }
        D3DPixelShader *GetPixelShader() const { return m_pPixelShader; }

    protected:
        // Ours; CD2 0x827B0080: registers the RenderWare shader under the ID, and compiles the two shaders if they are not
        // there yet.
        void Initialise(int nID, rw::graphics::Shader *pShader, D3DVertexShader **ppVertexShader,
            unsigned int *pVertexShaderIdentifier, D3DPixelShader **ppPixelShader, unsigned int *pPixelShaderIdentifier,
            const char *szFileName, const char *szVSEntry, const char *szPSEntry, const char *szDefines);
        // CD2 0x827A5538, name ours: Compile with the shader's own flags and defines. Several shader classes call it, so
        // it is an inline function.
        unsigned int CompileShaders(const char *filename, const char *vs_entry, const char *ps_entry, D3DVertexShader **vertex_shader,
            unsigned int *vs_identifier, D3DPixelShader **pixel_shader, unsigned int *ps_identifier, bool use_prebuilt)
        {
            return Compile(filename, vs_entry, GetVSFlags(), ps_entry, GetPSFlags(), m_szDefines, vertex_shader,
                vs_identifier, pixel_shader, ps_identifier, use_prebuilt);
        }
        // CD2 0x827B0230 (the parameters are CD2's): compiles the shaders of a file. ps_entry may be zero, and so may the
        // pointers; the results replace what they have.
        static unsigned int Compile(const char *filename, const char *vs_entry, unsigned int vs_flags, const char *ps_entry,
            unsigned int ps_flags, const char *defines, D3DVertexShader **vertex_shader, unsigned int *vs_identifier,
            D3DPixelShader **pixel_shader, unsigned int *ps_identifier, bool use_prebuilt);
        // The ID a shader gets when it has none of its own: its address in words. CD2 has it expanded in every constructor
        // (each divides the new object's address by 4, rounding toward zero, and stores it as the ID).
        // An approved exception to R4 (tools/cd2.py LINE_EXCEPTIONS): the ID is the address, so a pointer becomes an integer.
        int MakeID() const { return reinterpret_cast<int>(this) / 4; }

    private:
        // RuffKing's name: links the shader into the list of all.
        void Register()
        {
            m_pNext = ms_pRoot;
            ms_pRoot = this;
        }

        void Unregister()
        {
            cShader *pShader = ms_pRoot;
            while (pShader && pShader != this)
                pShader = pShader->m_pNext;
            if (pShader)
                ms_pRoot = m_pNext;
        }

        // CD2 0x827B0440: Reload, if the file's name contains the filter (or there is none).
        void ReloadShader(const char *filter, bool revert);

        unsigned char m_unmodelled04[4];
    protected:
        rw::graphics::Shader m_Shader;          // 0x08
        D3DVertexShader *m_pVertexShader;       // 0x3C
        D3DPixelShader *m_pPixelShader;         // 0x40
        unsigned int m_VertexShaderIdentifier;  // 0x44
        unsigned int m_PixelShaderIdentifier;   // 0x48
    private:
        unsigned int m_word4C;
        const char *m_szFileName;               // 0x50
        const char *m_szVSEntry;                // 0x54
        const char *m_szPSEntry;                // 0x58
        const char *m_szDefines;                // 0x5C
        cShader *m_pNext;                       // 0x60
        static cShader *ms_pRoot;               // CD2 0x838011CC

        CD2_LAYOUT_CHECKS(cShader,
            CD2_SIZE(cShader, 0x64)
            CD2_OFFSET(cShader, m_Shader, 0x08)
            CD2_OFFSET(cShader, m_pVertexShader, 0x3C)
            CD2_OFFSET(cShader, m_pPixelShader, 0x40)
            CD2_OFFSET(cShader, m_VertexShaderIdentifier, 0x44)
            CD2_OFFSET(cShader, m_PixelShaderIdentifier, 0x48)
            CD2_OFFSET(cShader, m_szFileName, 0x50)
            CD2_OFFSET(cShader, m_szDefines, 0x5C)
            CD2_OFFSET(cShader, m_pNext, 0x60))
    };

    // CD2's cached vertex/pixel shader setters. Their original names are unresolved.
    void Ext_82B8A7B0(D3DVertexShader *);
    void Ext_82B8A780(D3DPixelShader *);
}
#endif
