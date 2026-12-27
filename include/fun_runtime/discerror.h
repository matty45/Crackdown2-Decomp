// CD2 0x8264D530, name ours: called with a file's name when opening or reading it fails; for a file on the disc, the first
// call shows the console's dirty disc message (50 callers).
#ifndef FUN_RUNTIME_DISCERROR_H
#define FUN_RUNTIME_DISCERROR_H

namespace Fun_Runtime
{
    void CheckDiscError(const char *szFileName);
}

#endif
