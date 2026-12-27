// A log line that the release build drops: CD2 keeps the calls, with each line's values and no text, to one empty
// variadic function (0x82580578, shared by the linker with every other empty body). The script profiler's report
// (0x82772AC0) passes no text either, so a macro removed it. The name and the namespace are ours.
#ifndef GDB_LOG_H
#define GDB_LOG_H

namespace GDb
{
    // Inline: CD2's caller keeps a global in a register across the calls, so the link saw that the body writes nothing,
    // and its stack frame lacks the argument slots that a visible body adds when it is not inline.
    inline void LogValues(...)
    {
    }
}

#endif
