// Fun_Runtime::cPoolBase / cPool<T, N> (Crackdown 2): RuffKing's names (cDamageMorphManager::ms_MorphSectionPool is a
// cPool<Damage::cMorphSection,8000> there). Layout from CD2's code: cRopes' pool (VFX/cRopes.h) and
// cDamageMorphManager::ClearMorphSections (0x825FC728), whose expansion of ReturnOne reads the capacity at +4, the
// used count at +8, the put index at +0x10 and the free-slot array at +0x14.
#ifndef FUN_RUNTIME_POOL_H
#define FUN_RUNTIME_POOL_H

#include <new>
#include <string.h>

namespace Fun_Runtime
{
    class cPoolParentBase;

    // Pool with a ring buffer of free slots (vptr, capacity, used, get index, put index, avail array, objects, owner).
    template <class T>
    class cPoolBase
    {
    public:
        // RuffKing's constructor (capacity, available array, objects).
        cPoolBase(unsigned int nCapacity, void **pAvailable, unsigned char *pObjects)
        {
            // The counters before the capacity: CD2's GUID map constructor (0x82886290) keeps the dead copies of
            // zero and reloads the capacity that only this order of assignments leaves (an initializer list runs in
            // declaration order, the capacity first), and stores the counters in this order.
            m_nUsedCount = 0;
            m_nGetI = 0;
            m_nPutI = 0;
            m_nCapacity = nCapacity;
            m_pAvailable = pAvailable;
            m_pObjects = pObjects;
            m_pOwner = 0;
        }
        virtual ~cPoolBase();
        __forceinline T *GetOne()
        {
            T *result;
            if (m_nUsedCount < m_nCapacity)
            {
                T *p = (T *)m_pAvailable[m_nGetI];
                T *pRet;
                if (p)
                    pRet = new ((void *)p) T;
                else
                    pRet = 0;
                m_pAvailable[m_nGetI] = 0;
                if (++m_nGetI >= m_nCapacity)
                    m_nGetI = 0;
                ++m_nUsedCount;
                result = pRet;
            }
            else
            {
                result = 0;
            }
            return result;
        }
        // RuffKing's name: the list the pool reports to (fun_runtime/qlist.h).
        void SetOwner(cPoolParentBase *pOwner) { m_pOwner = pOwner; }
        // CD2 0x821E9BC0 (the pickups' pool) destroys the object first; the other pools' objects have no destructor.
        void ReturnOne(T *p)
        {
            p->~T();
            m_pAvailable[m_nPutI] = p;
            ++m_nPutI;
            --m_nUsedCount;
            if (m_nPutI >= m_nCapacity)
                m_nPutI = 0;
        }
    protected:
        unsigned int m_nCapacity;
        unsigned int m_nUsedCount;
        unsigned int m_nGetI;
        unsigned int m_nPutI;
        void **m_pAvailable;
        unsigned char *m_pObjects;
        cPoolParentBase *m_pOwner;
    };

    template <class T, unsigned int N>
    class cPool : public cPoolBase<T>
    {
    public:
        cPool() : cPoolBase<T>(N, m_dAvailable, m_dObjects)
        {
            for (unsigned int i = 0; i < N; ++i)
                m_dAvailable[i] = m_dObjects + i * sizeof(T);
        }
        virtual ~cPool() { Reset(); }
        void Reset();
    private:
        void *m_dAvailable[N];
        unsigned char m_dObjects[N * sizeof(T)];
    };

    template <class T, unsigned int N>
    void cPool<T, N>::Reset()
    {
        if (m_nUsedCount > 0)
        {
            bool bFree[N];
            memset(bFree, 1, N);
            for (unsigned int i = 0; i < N; ++i)
            {
                if (m_dAvailable[i] != 0)
                {
                    int nIndex = (int)(static_cast<T *>(m_dAvailable[i]) - reinterpret_cast<T *>(m_pObjects));
                    bFree[nIndex] = false;
                }
            }
            for (unsigned int i = 0; i < N; ++i)
            {
                if (bFree[i])
                    ReturnOne((T *)(m_dObjects + i * sizeof(T)));
            }
        }
    }
}

#endif // FUN_RUNTIME_POOL_H
