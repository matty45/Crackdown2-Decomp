// VFX/VFXShader.cpp: RuffKing's and Burn's Libraries/Shared/VFX/VFXShader.cpp, whose names these are. Written so far: the
// two functions that cShader::Compile and the effects call, and the two these pass their defines to.
#include "VFX/VFXShader.h"
#include "VFX/cShaderPack.h"
#include "cd2/memory.h"
#include "fun_runtime/Platform.h"
#include "rw/core/hash.h"
#include <stdio.h>
#include <string.h>
#include <string>

// CD2 0x8377D230 and 0x838012E4.
static VFX::cShaderPack *s_pShaderPack[64];
static unsigned int s_nShaderPackCount = 0;

namespace VFX
{
    // RuffKing's name: the shader packs of every data file. It is out of line there, as are the two functions below; CD2
    // expands all three in their callers.
    static inline void LoadShaderPacks()
    {
        for (unsigned int i = 0; i < RetDataFileCount(); ++i)
            LoadShaderPacks(RetDataFileList()[i]);
    }

    // The first shader anything asks for loads the packs of every data file.
    static inline D3DVertexShader *FindVertexShader(unsigned int identifier)
    {
        if (!s_nShaderPackCount)
            LoadShaderPacks();
        for (unsigned int i = 0; i < s_nShaderPackCount; ++i)
        {
            D3DVertexShader *pShader = s_pShaderPack[i]->GetVertexShader(identifier);
            if (pShader)
                return pShader;
        }
        return 0;
    }

    static inline D3DPixelShader *FindPixelShader(unsigned int identifier)
    {
        if (!s_nShaderPackCount)
            LoadShaderPacks();
        for (unsigned int i = 0; i < s_nShaderPackCount; ++i)
        {
            D3DPixelShader *pShader = s_pShaderPack[i]->GetPixelShader(identifier);
            if (pShader)
                return pShader;
        }
        return 0;
    }

    // CD2 0x827DD878. The file's directory is not part of the hash.
    unsigned int GetShaderHash(const char *filename, const D3DXMACRO *defines, const char *entry, const char *profile)
    {
        std::string str;
        const char *szSlash = strrchr(filename, '\\');
        const char *szName = szSlash ? szSlash + 1 : filename;
        if (defines)
        {
            for (; defines->Name; ++defines)
            {
                str += defines->Name;
                if (defines->Definition)
                    str += defines->Definition;
            }
        }
        str += entry;
        str += profile;
        str += szName;
        return rw::RwHash32String(str.c_str(), rw::RWHASH32_INIT);
    }

    // CD2 0x827DDA00.
    void GetDefinesString(const D3DXMACRO *defines, char (&string)[1024])
    {
        string[0] = 0;
        if (defines)
        {
            for (unsigned int i = 0; defines[i].Name; ++i)
            {
                char szDefine[256];
                if (i)
                    strcat_s(string, ";");
                if (defines[i].Definition)
                    sprintf_s(szDefine, "%s=%s", defines[i].Name, defines[i].Definition);
                else
                    strcpy_s(szDefine, defines[i].Name);
                strcat_s(string, szDefine);
            }
        }
        else
            strcpy_s(string, "_");
    }

    // CD2 0x827DDAD0. The messages go nowhere in CD2.
    HRESULT CreateVFXVertexShader(D3DDevice *device, const char *src_file, const D3DXMACRO *defines, const char *func,
        unsigned long flags, D3DVertexShader **shader, unsigned int *ret_identifier, bool use_prebuilt)
    {
        const char *szProfile = D3DXGetVertexShaderProfile(device);
        unsigned int nIdentifier = GetShaderHash(src_file, defines, func, szProfile);
        if (ret_identifier)
            *ret_identifier = nIdentifier;
        if (use_prebuilt)
            *shader = FindVertexShader(nIdentifier);
        if (*shader)
            return S_OK;

        ID3DXBuffer *pShader = 0;
        ID3DXBuffer *pErrorMsgs = 0;
        char szDefines[1024];
        GetDefinesString(defines, szDefines);
        char szMessage[2048];
        _snprintf_s(szMessage, _TRUNCATE, "vs:%s,%s,%s,%s,%d\n", src_file, szDefines, func, szProfile, flags);

        D3DXMACRO aDefines[64];
        aDefines[0].Name = "COMPILING_ON_XENON";
        aDefines[0].Definition = 0;
        unsigned int nDefines = 0;
        while (defines[nDefines].Name)
        {
            aDefines[nDefines + 1] = defines[nDefines];
            ++nDefines;
        }
        aDefines[nDefines + 1].Name = 0;
        aDefines[nDefines + 1].Definition = 0;

        HRESULT hr = D3DXCompileShaderFromFile(src_file, aDefines, 0, func, szProfile, flags, &pShader, &pErrorMsgs, 0);
        if (pErrorMsgs)
        {
            pErrorMsgs->GetBufferPointer();
            pErrorMsgs->Release();
        }
        if (SUCCEEDED(hr))
        {
            hr = device->CreateVertexShader(static_cast<const DWORD *>(pShader->GetBufferPointer()), shader);
            if (*shader)
                (*shader)->SetIdentifier(nIdentifier);
        }
        if (pShader)
            pShader->Release();
        return hr;
    }

    // CD2 0x823A10F8.
    HRESULT CreateVFXPixelShader(D3DDevice *device, const char *src_file, const D3DXMACRO *defines, const char *func,
        unsigned long flags, D3DPixelShader **shader, unsigned int *ret_identifier, bool use_prebuilt)
    {
        const char *szProfile = D3DXGetPixelShaderProfile(device);
        unsigned int nIdentifier = GetShaderHash(src_file, defines, func, szProfile);
        if (ret_identifier)
            *ret_identifier = nIdentifier;
        if (use_prebuilt)
            *shader = FindPixelShader(nIdentifier);
        if (*shader)
            return S_OK;

        ID3DXBuffer *pShader = 0;
        ID3DXBuffer *pErrorMsgs = 0;
        char szDefines[1024];
        GetDefinesString(defines, szDefines);
        char szMessage[2048];
        _snprintf_s(szMessage, _TRUNCATE, "ps:%s,%s,%s,%s,%d\n", src_file, szDefines, func, szProfile, flags);

        D3DXMACRO aDefines[64];
        aDefines[0].Name = "COMPILING_ON_XENON";
        aDefines[0].Definition = 0;
        unsigned int nDefines = 0;
        while (defines[nDefines].Name)
        {
            aDefines[nDefines + 1] = defines[nDefines];
            ++nDefines;
        }
        aDefines[nDefines + 1].Name = 0;
        aDefines[nDefines + 1].Definition = 0;

        HRESULT hr = D3DXCompileShaderFromFile(src_file, aDefines, 0, func, szProfile, flags, &pShader, &pErrorMsgs, 0);
        if (pErrorMsgs)
        {
            pErrorMsgs->GetBufferPointer();
            pErrorMsgs->Release();
        }
        if (SUCCEEDED(hr))
        {
            hr = device->CreatePixelShader(static_cast<const DWORD *>(pShader->GetBufferPointer()), shader);
            if (*shader)
                (*shader)->SetIdentifier(nIdentifier);
        }
        if (pShader)
            pShader->Release();
        return hr;
    }
}
