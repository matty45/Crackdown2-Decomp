// Global operator new/delete as CD2's game code sees them: plain XCreateHeapBlock / XDestroyHeapBlock calls, inlined
// at every new/delete. RuffKing's version took a memory type, file and line; CD2 retail has none of that.
// Confirmed byte-exact in CHARACTER/cNPCTintProfile.cpp (MakeNew, scalar deleting destructor).
// They are declared inline here so every source file inlines them, as the original build did.
#ifndef CD2_MEMORY_H
#define CD2_MEMORY_H

#include <stddef.h>

void *XCreateHeapBlock(unsigned int);
void XDestroyHeapBlock(void *);

inline void *operator new(size_t n) { return XCreateHeapBlock(n); }
// new[] of an array without constructors calls XCreateHeapBlock directly in CD2 too, after the compiler's size overflow
// check (cMission::HandleAttributes, 0x824596C8, allocates its zone arrays this way).
inline void *operator new[](size_t n) { return XCreateHeapBlock(n); }
inline void operator delete(void *p) { XDestroyHeapBlock(p); }
// delete[] of an array without destructors calls XDestroyHeapBlock directly in CD2 too (the cTurretDataPrototype and
// cVehicleDataPrototype destructors). Without this, a file that sees <new>'s out-of-line declaration calls ??_V instead.
inline void operator delete[](void *p) { XDestroyHeapBlock(p); }

#endif // CD2_MEMORY_H
