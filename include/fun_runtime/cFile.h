// Fun_Runtime::cFile: a file on the disc, the hard drive or a memory unit. Names from RuffKing's cfile.cpp; layout from
// CD2's destructor (0x82647AA8) and Open (0x82647AF8). RuffKing's Open and Create also take the byte order: CD2's
// callers pass none and both functions store the same one.
#ifndef FUN_RUNTIME_CFILE_H
#define FUN_RUNTIME_CFILE_H

#include <xtl.h>
#include "cd2/layout.h"

enum eEndian
{
    eEndian_Little = 0,
    eEndian_Big
};

namespace Fun_Runtime
{
    class cFile
    {
    public:
        cFile() : m_hFile(INVALID_HANDLE_VALUE) {}
        virtual ~cFile();                                       // CD2 0x82647AA8
        bool Open(const wchar_t *pInFileName, unsigned int AccessMode, unsigned int Attributes);    // CD2 0x82647AF8
        bool Create(const wchar_t *pInFileName, unsigned int AccessMode);                           // CD2 0x821D26A8
        void Close()
        {
            if (m_hFile != INVALID_HANDLE_VALUE)
            {
                ::CloseHandle(m_hFile);
                m_hFile = INVALID_HANDLE_VALUE;
            }
        }
        bool Write(const void *pBuffer, unsigned int BytesToWrite); // CD2 0x82647C58
        static bool DoesFileExist(const wchar_t *pFileName);        // CD2 0x82647EC0

    private:
        HANDLE m_hFile;         // 0x4
        eEndian m_Endian;       // 0x8

        CD2_LAYOUT_CHECKS(cFile,
            CD2_SIZE(cFile, 0xC)
            CD2_OFFSET(cFile, m_hFile, 0x4)
            CD2_OFFSET(cFile, m_Endian, 0x8))
    };
}

#endif
