// Fun_Runtime/Platform.cpp: RuffKing's and Burn's Libraries/Shared/Fundamental/Platform.cpp.
#include "fun_runtime/Platform.h"
#include "cd2/memory.h"
#include <string.h>

// CD2 0x8309E028, 0x8309E0A8, 0x8309DF54 and 0x83800C26.
static char *sDataFileList[32] = { "update:\\", "game:\\" };
static wchar_t *sDataFileListL[32] = { L"update:\\", L"d:\\" };
static unsigned int nDataFileCount = 2;
static bool bDataFileListComplete = false;

// CD2 expands both in all their callers.
unsigned int RetDataFileCount()
{
    return nDataFileCount;
}

const char *const *RetDataFileList()
{
    return sDataFileList;
}

// CD2 0x8264DF90.
void AddDataFile(const char *sDataFile)
{
    for (unsigned int i = 0; i < nDataFileCount; ++i)
    {
        if (!strcmp(sDataFile, sDataFileList[i]))
            return;
    }
    memmove(sDataFileList + 1, sDataFileList, sizeof(sDataFileList) - sizeof(sDataFileList[0]));
    memmove(sDataFileListL + 1, sDataFileListL, sizeof(sDataFileListL) - sizeof(sDataFileListL[0]));
    unsigned int nLength = strlen(sDataFile) + 1;
    char *sCopy = new char[nLength];
    sDataFileList[0] = sCopy;
    memcpy_s(sCopy, nLength, sDataFile, nLength);
    wchar_t *sCopyL = new wchar_t[nLength];
    sDataFileListL[0] = sCopyL;
    for (unsigned int i = 0; i < nLength; ++i)
        sDataFileListL[0][i] = sDataFile[i];
    ++nDataFileCount;
}

// CD2 0x8264E1E8.
void ResetDataFiles()
{
    for (unsigned int i = 0; i + 2 < nDataFileCount; ++i)
    {
        if (sDataFileList[i])
        {
            delete[] sDataFileList[i];
            sDataFileList[i] = 0;
        }
        if (sDataFileListL[i])
        {
            delete[] sDataFileListL[i];
            sDataFileListL[i] = 0;
        }
    }
    sDataFileList[0] = sDataFileList[nDataFileCount - 2];
    sDataFileList[1] = sDataFileList[nDataFileCount - 1];
    sDataFileListL[0] = sDataFileListL[nDataFileCount - 2];
    sDataFileListL[1] = sDataFileListL[nDataFileCount - 1];
    nDataFileCount = 2;
    bDataFileListComplete = false;
}
