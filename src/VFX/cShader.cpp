// src/VFX/cShader.cpp
//
// Class: cShader (namespace: VFX). The address range and the evidence for it are in config/splits.txt; Burn's object for
// it is cShader.obj, whose names these are.
#include "VFX/cShader.h"
#include "VFX/VFXShader.h"
#include "Renderer/Display.h"
#include "cd2/memory.h"
#include <stdio.h>
#include <string.h>

namespace VFX
{
    cShader *cShader::ms_pRoot;

    // CD2 0x827B0030. The RenderWare shader's destructor takes it out of the manager.
    cShader::~cShader()
    {
        Unregister();
    }

    // The shaders' own data needs nothing: CD2 keeps one empty function for both.
    static void ReleaseNothing(void *, void *) {}
    static void UnfixNothing(void *, void *) {}

    static const unsigned short sc_DataTypes[] = { 5, 6, 0x3FF };

    // CD2 0x827B0080.
    void cShader::Initialise(int nID, rw::graphics::Shader *pShader, D3DVertexShader **ppVertexShader,
        unsigned int *pVertexShaderIdentifier, D3DPixelShader **ppPixelShader, unsigned int *pPixelShaderIdentifier,
        const char *szFileName, const char *szVSEntry, const char *szPSEntry, const char *szDefines)
    {
        if (pShader == rw::graphics::ShaderManager::GetShader(nID))
            pShader->AddRef();
        m_szFileName = szFileName;
        m_szVSEntry = szVSEntry;
        m_szPSEntry = szPSEntry;
        m_szDefines = szDefines;
        if (!*ppVertexShader)
            CompileShaders(szFileName, szVSEntry, szPSEntry, ppVertexShader, pVertexShaderIdentifier, ppPixelShader,
                pPixelShaderIdentifier, true);
        rw::graphics::Shader::RegisterData(0x3FF, ReleaseNothing, UnfixNothing, 0);
        rw::graphics::Shader::Initialize(pShader, nID, 0, 0, 0);
        pShader->SetDataTypes(3, sc_DataTypes);
        pShader->SetDispatchCallback(GetDispatchCallback());
        if (UsesDrawCallback())
        {
            vf10();
            g_aShaderDrawCallbacks[nID] = GetDrawCallback();
        }
    }

    // CD2 0x8224F3C8.
    unsigned int cShader::ParseDefines(const char *defines, D3DXMACRO *macro, unsigned int max_macro)
    {
        unsigned int nMacros = 0;
        if (defines)
        {
            const char *szDefine = defines;
            while (*szDefine && nMacros < max_macro - 1)
            {
                const char *szEnd = strchr(szDefine, ';');
                const char *szEquals = strchr(szDefine, '=');
                if (!szEnd)
                    szEnd = szDefine + strlen(szDefine);
                if (szEquals && szEquals < szEnd)
                {
                    unsigned int nLength = szEquals - szDefine;
                    char *szName = new char[nLength + 1];
                    memcpy(szName, szDefine, nLength);
                    szName[nLength] = 0;
                    macro[nMacros].Name = szName;
                    const char *szValue = szEquals + 1;
                    nLength = szEnd - szValue;
                    char *szDefinition = new char[nLength + 1];
                    memcpy(szDefinition, szValue, nLength);
                    szDefinition[nLength] = 0;
                    macro[nMacros].Definition = szDefinition;
                }
                else
                {
                    unsigned int nLength = szEnd - szDefine;
                    char *szName = new char[nLength + 1];
                    memcpy(szName, szDefine, nLength);
                    szName[nLength] = 0;
                    macro[nMacros].Name = szName;
                    macro[nMacros].Definition = 0;
                }
                szDefine = szEnd;
                if (*szDefine == ';')
                    ++szDefine;
                ++nMacros;
            }
        }
        macro[nMacros].Name = 0;
        macro[nMacros].Definition = 0;
        return nMacros;
    }

    // CD2 0x827B01D8. Inline, but in this file: CD2 expands it twice in Compile, and its one copy, for a caller in another
    // object (0x8276A128), lies here.
    inline void cShader::DestroyDefines(D3DXMACRO *macro, unsigned int max_macro)
    {
        for (unsigned int i = 0; i < max_macro; ++i)
        {
            if (!macro[i].Name && !macro[i].Definition)
                break;
            delete[] macro[i].Name;
            delete[] macro[i].Definition;
        }
    }

    // CD2 0x827B0230.
    unsigned int cShader::Compile(const char *filename, const char *vs_entry, unsigned int vs_flags, const char *ps_entry,
        unsigned int ps_flags, const char *defines, D3DVertexShader **vertex_shader, unsigned int *vs_identifier,
        D3DPixelShader **pixel_shader, unsigned int *ps_identifier, bool use_prebuilt)
    {
        BOOL bCompiled = TRUE;
        D3DVertexShader *pVertexShader = 0;
        unsigned int VertexShaderIdentifier = 0;
        unsigned int PixelShaderIdentifier = 0;
        D3DPixelShader *pPixelShader = 0;
        D3DXMACRO macros[17];
        strrchr(filename, '\\');
        macros[0].Name = "COMPILE_VS";
        macros[0].Definition = 0;
        ParseDefines(defines, macros + 1, 16);
        if (FAILED(CreateVFXVertexShader(g_Display.GetDevice(), filename, macros, vs_entry, vs_flags, &pVertexShader,
                &VertexShaderIdentifier, use_prebuilt)))
            bCompiled = FALSE;
        DestroyDefines(macros + 1, 16);
        if (bCompiled && ps_entry)
        {
            macros[0].Name = "COMPILE_PS";
            macros[0].Definition = 0;
            ParseDefines(defines, macros + 1, 16);
            if (FAILED(CreateVFXPixelShader(g_Display.GetDevice(), filename, macros, ps_entry, ps_flags, &pPixelShader,
                    &PixelShaderIdentifier, use_prebuilt)))
                bCompiled = FALSE;
            DestroyDefines(macros + 1, 16);
        }
        if (bCompiled)
        {
            if (vertex_shader)
            {
                if (*vertex_shader)
                    (*vertex_shader)->Release();
                *vertex_shader = pVertexShader;
                *vs_identifier = VertexShaderIdentifier;
            }
            if (pixel_shader)
            {
                if (*pixel_shader)
                    (*pixel_shader)->Release();
                *pixel_shader = pPixelShader;
                *ps_identifier = PixelShaderIdentifier;
            }
        }
        else
        {
            if (pVertexShader)
                pVertexShader->Release();
            if (pPixelShader)
                pPixelShader->Release();
        }
        return bCompiled;
    }

    // CD2 0x827B0440. The message goes nowhere in CD2.
    void cShader::ReloadShader(const char *filter, bool revert)
    {
        const char *szFileName = m_szFileName;
        if (!filter || stristr(szFileName, filter))
        {
            char szMessage[2048];
            sprintf_s(szMessage, "%s %s (vs=%s,ps=%s,def=%s)\n", revert ? "Reverting" : "Reloading", szFileName,
                m_szVSEntry, m_szPSEntry, m_szDefines);
            CompileShaders(szFileName, m_szVSEntry, m_szPSEntry, &m_pVertexShader, &m_VertexShaderIdentifier,
                &m_pPixelShader, &m_PixelShaderIdentifier, revert);
        }
    }
}
