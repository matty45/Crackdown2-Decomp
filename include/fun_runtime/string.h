// Fun_Runtime::cString: wide counterpart of cStringc from the reference cString.h.
// CD2's cAIAnimEventProfile destructor uses the 28-byte string layout and an 8-wchar small buffer.
#ifndef FUN_RUNTIME_STRING_H
#define FUN_RUNTIME_STRING_H

#define _SECURE_SCL 0
#include <string>
#include "fun_runtime/allocator.h"
#include "fun_runtime/stringc.h"
#include "cd2/layout.h"

namespace Fun_Runtime
{
    class cString : public std::basic_string<wchar_t, std::char_traits<wchar_t>, cAllocator<wchar_t> >
    {
    public:
        cString() {}
        cString(const char *text);
        cString(const wchar_t *_Ptr); // CD2 0x82438348
        // Reference cString.h names this wide-to-narrow conversion; CD2's arena linker calls it out of line.
        cStringc c_strc() const;

        CD2_LAYOUT_CHECKS(cString, CD2_SIZE(cString, 0x1C))
    };

    // RuffKing's; CD2 0x8264EC40 formats into a buffer, cuts what does not fit and returns the buffer.
    char *StringPrintf(char *pBuffer, const unsigned int BufferSize, const char *pString, ...);

    // RuffKing's Fundamental.cpp (0x82723D28 there); CD2 0x82640D70 builds the same "LogFiles\\" path.
    cString BuildLogfileName(const cString &Prefix, const cString &Suffix);
}

#endif
