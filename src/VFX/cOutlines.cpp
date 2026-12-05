// src/VFX/cOutlines.cpp
//
// Class: cOutlines (namespace: VFX). Set up automatically: no function is matched yet. The address range and the
// evidence for it are in config/splits.txt; RuffKing's object for it is cOutlines.obj.
//
// Reference layout from a later build of the same codebase (a starting point, not CD2's: verify it against CD2's code;
// refs/ is not in the public repository: maintainers provide it on request; see AGENTS.md):
// refs/ruffking_pdb_ref/DevBranches/Kingdoms/Source/Code/Libraries/Shared/VFX/cOutlines.h.
//
// Declare the class in a header under include/, marked as a stand-in with its evidence, and reuse the shared headers in
// include/ for any of its bases already declared there; read docs/matching-notes.md first. The open functions:
//     py -I tools/cd2.py tasks src/VFX/cOutlines.cpp

#include "fun_runtime/inheritance_registrar.h"
#include "gom/non_game_base.h"
#include "rws/classfactory.h"
#include "VFX/cOutlines.h"
#include "cd2/memory.h"
#include "rw/rwmem.h"
#include <stdlib.h>
#include <xtl.h>
#include <d3d9.h>

namespace VFX
{
    // CD2 0x83801164 (read by 0x827A1470 to select a shader); RuffKing's name and type.
    __int32 g_OutlineMode;

    const Fun_Runtime::cClass &cOutlines::RetClass() const
    {
        return *ms_pcOutlinesClass;
    }

    bool cOutlines::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcOutlinesClass->IsA(c);
    }

    const char *cOutlines::RetClassName() const
    {
        return "cOutlines";
    }

    Fun_Runtime::cClass &cOutlines::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cOutlinesClass = new Fun_Runtime::cClass(0x1027FA, "cOutlines", 0x460);
        return *cOutlinesClass;
    }

    D3DVertexDeclaration *CreateRopeVertexDecl(const D3DVERTEXELEMENT9 *);

    // CD2 0x827A0CF0: lazily builds the two-stream vertex declaration used by the outline full-screen passes.
    static D3DVertexDeclaration *s_pOutlineVertexDecl;

    void CheckVertexDecl(D3DDevice *pDevice)
    {
        if (s_pOutlineVertexDecl == 0)
        {
            D3DVERTEXELEMENT9 elements[3] =
            {
                { 0, 0, 0x1A23A6, 0, 0, 0 },
                { 0, 16, 0x2C23A5, 0, 5, 0 },
                D3DDECL_END()
            };
            s_pOutlineVertexDecl = CreateRopeVertexDecl(elements);
        }
    }

    // CD2 0x827A0CA0: afterlight GPU timing accumulator; 0x827A0C90 records the current time into it.
    static LARGE_INTEGER s_GPUTimerStart;

    void GPUTimerStartCallback(unsigned long context)
    {
        QueryPerformanceCounter(&s_GPUTimerStart);
    }

    void GPUTimerEndCallback(LARGE_INTEGER *pTime)
    {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        pTime->QuadPart = pTime->QuadPart - s_GPUTimerStart.QuadPart + now.QuadPart;
    }

    const Fun_Runtime::cClass *cOutlines::ms_pcOutlinesClass = &cOutlines::StaticCreateClass();

    static RWS::CClassFactory::CRegistrar cOutlinesRegistrar(
        "cOutlines", cOutlines::MakeNew, 0x460, false);

    // CD2 0x83007820: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cOutlinescNonGameBaseInheritRegistrar(
        VFX::cOutlines::StaticCreateClass(), cNonGameBase::StaticCreateClass());

    // CD2 0x827A0B98: the class-factory constructor; the constructor stays out of line.
    RWS::CAttributeHandler *cOutlines::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cOutlines;
    }

    // CD2 0x827A1058: unpacks a D3DCOLOR attribute into the [0,1] float colour the PS parameters hold.
    void cOutlines::GetAsColour(__vector4 *v, RWS::CAttributeCommandIterator &attr_it)
    {
        unsigned int colour = rwSwap32(attr_it->GetAs_UInt32());
        __vector4 packed = __vsldoi(__lvlx(&colour, 0), __lvlx(&colour, 0), 4);
        __vector4 unpacked = __vupkd3d(packed, VPACK_D3DCOLOR);
        const __vector4 scale = { 8388608.0f / 255.0f, 8388608.0f / 255.0f, 8388608.0f / 255.0f, 8388608.0f / 255.0f };
        const __vector4 bias = { -8388608.0f / 255.0f, -8388608.0f / 255.0f, -8388608.0f / 255.0f, -8388608.0f / 255.0f };
        *v = __vmaddfp(scale, unpacked, bias);
    }

    // CD2 0x827A3390: console command registered by the constructor; name from RuffKing.
    void cOutlines::EnableAfterlightTiming(void *pObjectUntyped, wchar_t *sArgs)
    {
        cOutlines *pObject = static_cast<cOutlines *>(pObjectUntyped);
        pObject->m_EnableAfterlightGPUTiming = _wtoi(sArgs) != 0;
    }

    // CD2 0x827A3F30: script method registered in the object's method table; name from RuffKing.
    void SetOutlineMode(void *pObjectUntyped, wchar_t *sArgs)
    {
        g_OutlineMode = _wtoi(sArgs);
    }
}
