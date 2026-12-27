// The effects' shader compiler (Burn's VFX/VFXShader.h, whose names these are; its functions also take a vertex
// declaration and strides).
#ifndef VFX_VFXSHADER_H
#define VFX_VFXSHADER_H

#include <xtl.h>
#include <d3dx9.h>

namespace VFX
{
    // CD2 0x827DDAD0 and 0x823A10F8: with use_prebuilt, take the shader from a loaded shader pack if one has it; else
    // compile the file. ret_identifier gets the hash the packs know the shader by.
    HRESULT CreateVFXVertexShader(D3DDevice *device, const char *src_file, const D3DXMACRO *defines, const char *func,
        unsigned long flags, D3DVertexShader **shader, unsigned int *ret_identifier, bool use_prebuilt);
    HRESULT CreateVFXPixelShader(D3DDevice *device, const char *src_file, const D3DXMACRO *defines, const char *func,
        unsigned long flags, D3DPixelShader **shader, unsigned int *ret_identifier, bool use_prebuilt);

    // CD2 0x827DD510: the shader packs of one data file (RuffKing's takes no argument).
    void LoadShaderPacks(const char *path);
    // CD2 0x827DD878 (RuffKing's name): the hash of the defines, the function, the profile and the file's name.
    unsigned int GetShaderHash(const char *filename, const D3DXMACRO *defines, const char *entry, const char *profile);
    // CD2 0x827DDA00 (name ours): the defines as one string, "A;B=C", for the message; "_" for none.
    void GetDefinesString(const D3DXMACRO *defines, char (&string)[1024]);
}

#endif
