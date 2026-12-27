// VFX::cDefinedShader: a shader whose file, entry points and defines a traits structure gives (RuffKing's cShader.h; there
// each structure belongs to the class that draws with the shader, and is named cShader_X_Traits). CD2 has 209 of them,
// each with the same four functions in the object that creates the shader: the dispatch callback, its getter (virtual slot
// 1), the constructor and the deleting destructor (slot 0). The getter and the callback are CD2's own: RuffKing's shaders
// have GetName and Reload in their place. The strings are CD2's constructors'; DEFINE_SHADER is ours.
#ifndef VFX_CDEFINEDSHADER_H
#define VFX_CDEFINEDSHADER_H
#include "VFX/cShader.h"
namespace VFX
{
    // A shader's own data is in its traits: CD2 allocates 0x68 bytes for the rays' shader of the god rays (0x827979BC) and
    // then calls a constructor like any other's (0x827973C0), which a class derived from the shader would follow with a
    // table of its own.
    template <class Traits> class cDefinedShader : public cShader, public Traits
    {
    public:
        cDefinedShader()
        {
            ms_pInstance = this;
            m_pVertexShader = 0;
            m_VertexShaderIdentifier = 0;
            m_pPixelShader = 0;
            m_PixelShaderIdentifier = 0;
            Initialise(MakeID(), &m_Shader, &m_pVertexShader, &m_VertexShaderIdentifier, &m_pPixelShader,
                &m_PixelShaderIdentifier, Traits::GetFileName(), Traits::GetVSEntry(), Traits::GetPSEntry(),
                Traits::GetDefines());
        }
        cDefinedShader(D3DVertexShader *pVertexShader, unsigned int VertexShaderIdentifier, D3DPixelShader *pPixelShader,
            unsigned int PixelShaderIdentifier)
        {
            ms_pInstance = this;
            m_pVertexShader = pVertexShader;
            m_VertexShaderIdentifier = VertexShaderIdentifier;
            m_pPixelShader = pPixelShader;
            m_PixelShaderIdentifier = PixelShaderIdentifier;
            Initialise(MakeID(), &m_Shader, &m_pVertexShader, &m_VertexShaderIdentifier, &m_pPixelShader,
                &m_PixelShaderIdentifier, Traits::GetFileName(), Traits::GetVSEntry(), Traits::GetPSEntry(),
                Traits::GetDefines());
        }
        virtual ~cDefinedShader() { ms_pInstance = 0; }
        // CD2 has five of these out of line (0x827E9608, 0x827E9840, 0x827E9A78, 0x827E9CB0, 0x827E9EE8), all in the
        // particle manager's file; the name is ours. The shader, or zero if it does not compile.
        static cDefinedShader *Create()
        {
            D3DVertexShader *pVertexShader = 0;
            D3DPixelShader *pPixelShader = 0;
            unsigned int VertexShaderIdentifier = 0;
            unsigned int PixelShaderIdentifier = 0;
            if (Compile(Traits::GetFileName(), Traits::GetVSEntry(), 0, Traits::GetPSEntry(), 0, Traits::GetDefines(),
                    &pVertexShader, &VertexShaderIdentifier, &pPixelShader, &PixelShaderIdentifier, true))
                return new cDefinedShader(pVertexShader, VertexShaderIdentifier, pPixelShader, PixelShaderIdentifier);
            return 0;
        }
        // The RenderWare shader's callback: sets the constants and the two shaders.
        static bool Dispatch(unsigned int flags)
        {
            if (ms_pInstance)
            {
                ms_pInstance->SetConstants(flags);
                cDefinedShader *pShader = ms_pInstance;
                Ext_82B8A7B0(pShader->m_pVertexShader);
                Ext_82B8A780(pShader->m_pPixelShader);
            }
            return true;
        }
        virtual rw::graphics::Shader::DispatchCallback GetDispatchCallback() const { return &Dispatch; }
        virtual void SetConstants(unsigned int) {}
        virtual unsigned int vf3() const { return 0x3FF; }
        virtual bool vf4() const { return true; }

    private:
        static cDefinedShader *ms_pInstance;
    };
    template <class Traits> cDefinedShader<Traits> *cDefinedShader<Traits>::ms_pInstance;

#define DEFINE_SHADER(name, file, vs, ps, defines)                                                                             \
    struct cShader_##name##_Traits                                                                                             \
    {                                                                                                                          \
        static const char *GetFileName() { return file; }                                                                      \
        static const char *GetVSEntry() { return vs; }                                                                         \
        static const char *GetPSEntry() { return ps; }                                                                         \
        static const char *GetDefines() { return defines; }                                                                    \
    };                                                                                                                         \
    typedef cDefinedShader<cShader_##name##_Traits> cShader_##name;
}
#endif
