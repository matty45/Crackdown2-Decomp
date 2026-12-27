// unknown::cScriptDirectoryList: STAND-IN, names ours. The part of cScriptManager at 0x80: up to 32 script directories and
// their count. Evidence: CD2's Add (0x8276E598) assigns the string to entry [count++]; the manager's constructor
// (0x82770388) adds "Config\", "Fundamental\" and four more, and its begin-play handler (0x82770F48) runs the scripts of
// each entry.
#ifndef UNKNOWN_CSCRIPTDIRECTORYLIST_H
#define UNKNOWN_CSCRIPTDIRECTORYLIST_H

#include "fun_runtime/stringc.h"
#include "cd2/layout.h"

namespace unknown
{
    class cScriptDirectoryList
    {
    public:
        cScriptDirectoryList() : m_nDirectories(0) {}
        void Add(const char *pDirectory);   // CD2 0x8276E598

    private:
        Fun_Runtime::cStringc m_Directories[32];
        unsigned char m_nDirectories;       // 0x380

        CD2_LAYOUT_CHECKS(cScriptDirectoryList,
            CD2_SIZE(cScriptDirectoryList, 0x384)
            CD2_OFFSET(cScriptDirectoryList, m_nDirectories, 0x380))
    };
}

#endif
