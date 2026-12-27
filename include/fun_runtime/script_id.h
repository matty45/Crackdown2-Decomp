// Fun_Runtime::cScriptID (Crackdown 2): the four-byte ID a script holds as a light userdata. The name is ours. The class
// is seen from its use: cAIEvent's script method "RetID" (0x8243D618) returns it through a hidden pointer, "HasID"
// (0x8243D600) and cScriptHost's "SubscribeWithID" (invoke 0x8276FEA0) take it by value, and 0x82772350 reads one from
// the Lua stack.
#ifndef FUN_RUNTIME_SCRIPT_ID_H
#define FUN_RUNTIME_SCRIPT_ID_H

#include "cd2/layout.h"

namespace Fun_Runtime
{
    class cScriptID
    {
    public:
        cScriptID() {}
        explicit cScriptID(unsigned int nID) : m_nID(nID) {}

        unsigned int m_nID;

        CD2_LAYOUT_CHECKS(cScriptID, CD2_SIZE(cScriptID, 0x4))
    };
}

#endif // FUN_RUNTIME_SCRIPT_ID_H
