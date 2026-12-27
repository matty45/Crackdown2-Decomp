// Shared cVector wrapper, originally reconstructed for cRopes.
// RuffKing's Fun_Runtime::cVector declares its own operator[] (both forms), back, pop_back, push_back and zero_size; the
// two CD2 code shows are modelled. push_back is called out of line; clear() is std::vector's, which LTCG expands or calls
// depending on the site. operator[] goes through begin(): c2 then keeps the element's base in a coloured variable, as CD2
// does in every indexed read that tells the two apart (docs/matching-notes.md, "Vector elements"). The 16-byte layout is the XDK vector plus its allocator slot.
#ifndef FUN_RUNTIME_VECTOR_H
#define FUN_RUNTIME_VECTOR_H

#define _SECURE_SCL 0
#include <vector>
#include "fun_runtime/allocator.h"

namespace Fun_Runtime
{
    template <class T>
    class cVector : public std::vector<T, cAllocator<T> >
    {
    public:
        // Reference cvector.h exposes the standard-container base under this name.
        typedef std::vector<T, cAllocator<T> > MyBase;
        cVector() : MyBase() {}
        explicit cVector(size_type n) : MyBase(n) {}
        void push_back(const T &value);
        T &operator[](unsigned int i) { return begin()[i]; }
        const T &operator[](unsigned int i) const { return begin()[i]; }
    };

    template <class T>
    void cVector<T>::push_back(const T &value)
    {
        // RuffKing's growth (0x82745D50 there), and CD2's: half as much again, before the base class would grow.
        if (size() == capacity())
            reserve(static_cast<size_type>((capacity() + 1.0f) * 1.5f + 0.6f));
        MyBase::push_back(value);
    }
}

#endif
