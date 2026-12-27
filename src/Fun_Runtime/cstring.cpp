// RuffKing cstring.obj (Libraries/Shared/Fundamental/cstring.cpp). Only StringPrintf, whose variadic parameters decide how
// much stack its callers reserve, is here (config/splits.txt).
#include "fun_runtime/string.h"
#include <stdarg.h>
#include <stdio.h>

namespace Fun_Runtime
{
    char *StringPrintf(char *pBuffer, const unsigned int BufferSize, const char *pString, ...)
    {
        va_list multiargs;
        va_start(multiargs, pString);
        _vsnprintf_s(pBuffer, BufferSize, _TRUNCATE, pString, multiargs);
        va_end(multiargs);
        pBuffer[BufferSize - 1] = 0;
        return pBuffer;
    }
}
