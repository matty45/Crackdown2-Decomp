// STAND-IN: pointer-element specialization of the reference cVectorip<T,N>.
// The reference places last_ at 0 and its 16-byte-aligned inline storage at 0x10.
// CD2 cVehicle::RetNumberOfSeats (0x826D5008) confirms the pointer difference.
#ifndef FUN_RUNTIME_VECTORIP_H
#define FUN_RUNTIME_VECTORIP_H
#include <algorithm>
#include <new>
#include <string.h>
#include "cd2/layout.h"
namespace Fun_Runtime
{
    // RuffKing's uninitialized_array<T,N>: storage for N elements that constructs and destroys none of them, aligned by
    // a 16-byte member of its union (forceAlignStruct).
    template <class T, unsigned int N>
    class uninitialized_array
    {
    public:
        T *begin() { return reinterpret_cast<T *>(buffer_); }
        const T *begin() const { return reinterpret_cast<const T *>(buffer_); }
    private:
        struct __declspec(align(16)) forceAlignStruct { char aByte_; };
        union
        {
            char buffer_[N * sizeof(T)];
            forceAlignStruct dummy2_;
        };
    };

    // Object elements (RuffKing's cVectorip<Vehicle::cVehicleTurret,3>: last_ at 0, its uninitialized_array of the
    // elements at 0x10, 0x1B0 bytes). CD2's cVehicle::RetVehicleTurret (0x826D5020) divides the byte difference by the
    // element size; cVehicle's destructor (0x826CE0E8) destroys the elements from the first to last_, as RuffKing's
    // destructor's destroy(begin, last_) does.
    template <class T, unsigned int N>
    class cVectorip
    {
    public:
        // Ordinary inline, left to the LTCG inliner: CD2's cLOD4Environment destructor (0x82807A38) calls its
        // instantiation's out-of-line copy (0x828087A0), where cVehicle's (0x826CE0E8) expands the destroy loop.
        inline ~cVectorip() { destroy(begin(), last_); }
        T *begin() { return data_.begin(); }
        const T *begin() const { return data_.begin(); }
        T *end() { return last_; }
        const T *end() const { return last_; }
        unsigned int size() const { return last_ - data_.begin(); }
        T &operator[](unsigned int i) { return begin()[i]; }
        // RuffKing's object-element push_back: CD2's AddEnvBlockToTeleportList_Callback (0x8280A450) tests size()
        // against the capacity, constructs the element in place with placement new's null test, and advances last_.
        void push_back(const T &val)
        {
            if (size() < N)
            {
                ::new (static_cast<void *>(last_)) T(val);
                ++last_;
            }
        }
    protected:
        __forceinline void destroy(T *first, T *last)
        {
            while (first != last) (first++)->~T();
        }
    private:
        T *last_;
        uninitialized_array<T, N> data_;
        CD2_LAYOUT_CHECKS(cVectorip,
            CD2_SIZE(cVectorip, (16 + N * sizeof(T) + 15) & ~15)
            CD2_OFFSET(cVectorip, last_, 0)
            CD2_OFFSET(cVectorip, data_, 0x10))
    };
    template <class T, unsigned int N>
    class cVectorip<T *, N>
    {
    public:
        cVectorip() : last_(data_) {}
        unsigned int size() const { return last_ - data_; }
        bool empty() const { return data_ == last_; }
        T *&operator[](unsigned int i) { return data_[i]; }
        // Pointer iterators, as cDocksMission's mission loops (0x82474A40, 0x82474D60) walk the inline storage.
        T **begin() { return data_; }
        T **end() { return last_; }
        T *const *begin() const { return data_; }
        T *const *end() const { return last_; }
        // RuffKing's checks the capacity first; CD2's expansion (cAmbientEventMission::HandleAttributes, 0x8248DFC0)
        // only constructs the element in place, with placement new's null test, and reloads last_ to advance it.
        void push_back(T *const &val)
        {
            ::new (static_cast<void *>(last_)) T *(val);
            ++last_;
        }
        // RuffKing's clear(); CD2 expands it in cGlobalLightManager::RemoveAllLights (0x827FC730) as
        // erase(begin(), end()).
        void clear() { erase(begin(), end()); }
        // RuffKing's range erase; CD2's inlined clear computes the element count from the two iterators.
        T **erase(T **first, T **last)
        {
            erase_n(first, last - first);
            return first;
        }
        // RuffKing's (out of line there: cVectorip<Damage::Response *,64>::erase 0x82993930, erase_n 0x82991F40);
        // CD2 expands both in cLOD4Environment's destructor (0x82807A38), without erase_n's capacity check.
        T **erase(T **pos)
        {
            if (pos == last_)
                --last_;
            else
                erase_n(pos, 1);
            return pos;
        }
    protected:
        // RuffKing's static capacity_check(unsigned int): there a call, whose body reports a failed assertion. In CD2 it
        // leaves no instructions, but erase_n's count keeps a register of its own, as the retail form of an assertion,
        // __assume, gives (cOwningVectorip's destructor, 0x82772780); an empty body or none does not.
        static void capacity_check(unsigned int n) { __assume(n <= N); }
        void erase_n(T **pos, unsigned int n)
        {
            capacity_check(size() - n);
            last_ = std::copy(pos + n, last_, pos);
        }
    private:
        T **last_;
        __declspec(align(16)) T *data_[N];
        CD2_LAYOUT_CHECKS(cVectorip,
            CD2_SIZE(cVectorip, (16 + N * sizeof(T *) + 15) & ~15)
            CD2_OFFSET(cVectorip, last_, 0)
            CD2_OFFSET(cVectorip, data_, 0x10))
    };
}
#endif
