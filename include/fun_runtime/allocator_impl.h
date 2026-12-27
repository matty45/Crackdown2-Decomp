// cAllocator::allocate's body, for a file where CD2 expands it: the script profiler's map node allocation (0x82773A28).
// Every other user leaves it external (fun_runtime/allocator.h).
#ifndef FUN_RUNTIME_ALLOCATOR_IMPL_H
#define FUN_RUNTIME_ALLOCATOR_IMPL_H

#include "fun_runtime/allocator.h"
#include "fun_runtime/heap.h"

namespace Fun_Runtime
{
    template <class T>
    inline typename cAllocator<T>::pointer cAllocator<T>::allocate(size_type n)
    {
        return static_cast<pointer>(FunMalloc(n * sizeof(T), __alignof(T), 0));
    }
}

#endif
