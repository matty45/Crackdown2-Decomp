// hkMemory: Havok's memory manager, from Burn's hkbase/memory/hkmemory.h (names, slot order; the 0x2C-byte object is not
// modelled: only the interface is used). CD2 calls slot 4 (allocateChunk) and slot 5 (deallocateChunk) of the object
// that 0x832CFB18 points to, with the class numbers of the enumeration below.
#ifndef HAVOK_HKMEMORY_H
#define HAVOK_HKMEMORY_H

// Burn's enumeration, the members CD2's modelled code passes.
enum HK_MEMORY_CLASS
{
    HK_MEMORY_CLASS_ACTION = 0x26,
    HK_MEMORY_CLASS_PHANTOM = 0x2E
};

class hkMemory
{
public:
    virtual void *allocate(int nbytes, HK_MEMORY_CLASS cl) = 0;
    virtual void deallocate(void *p) = 0;
    virtual void *alignedAllocate(int alignment, int nbytes, HK_MEMORY_CLASS cl) = 0;
    virtual void alignedDeallocate(void *p) = 0;
    virtual void *allocateChunk(int nbytes, HK_MEMORY_CLASS cl) = 0;
    virtual void deallocateChunk(void *p, int nbytes, HK_MEMORY_CLASS cl) = 0;

    static hkMemory &getInstance() { return *s_instance; }
    static hkMemory *s_instance; // 0x832CFB18
};

#endif // HAVOK_HKMEMORY_H
