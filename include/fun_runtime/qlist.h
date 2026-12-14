// Fun_Runtime::cQNode / cQList: RuffKing's pool-backed doubly linked list (cqlist.h; names and member layout from its
// PDB). CD2's code for the GUID map (src/Editor/cGUIDLinker.cpp) confirms the layout: a node is (previous, next, data),
// a list (vptr, pool, head, tail, count), and a list registers itself as its pool's owner.
#ifndef FUN_RUNTIME_QLIST_H
#define FUN_RUNTIME_QLIST_H

#include "fun_runtime/pool.h"

namespace Fun_Runtime
{
    // RuffKing's base of the lists a pool reports to when it is destroyed.
    class cPoolParentBase
    {
    public:
        virtual void PoolBeingDestroyed() = 0;
    };

    template <class T>
    class cQNode
    {
    public:
        cQNode *m_pPrev;
        cQNode *m_pNext;
        T m_Data;
    };

    template <class T, unsigned int N, unsigned int M>
    class cQList : public cPoolParentBase
    {
    public:
        typedef cQNode<T> QLNode;
        typedef cPoolBase<QLNode> PoolType;

        // RuffKing's order: CD2's GUID map stores the tail, head, count and pool in that order.
        cQList()
        {
            m_pHead = m_pTail = 0;
            m_Count = 0;
            m_pPool = 0;
        }
        ~cQList();
        virtual void PoolBeingDestroyed();
        QLNode *GetHead() { return m_pHead; }
        // RuffKing's name (inline there; its debug build asserts the list is empty first).
        void Init(PoolType *pPool)
        {
            m_pPool = pPool;
            pPool->SetOwner(this);
        }
        T *AddHead();
        void UnLink(QLNode *pNode)
        {
            if (m_pTail == pNode)
                m_pTail = pNode->m_pPrev;
            if (m_pHead == pNode)
                m_pHead = pNode->m_pNext;
            if (pNode->m_pPrev)
                pNode->m_pPrev->m_pNext = pNode->m_pNext;
            if (pNode->m_pNext)
                pNode->m_pNext->m_pPrev = pNode->m_pPrev;
            pNode->m_pNext = 0;
            pNode->m_pPrev = 0;
        }
        void RemoveNode(QLNode *pNode)
        {
            UnLink(pNode);
            --m_Count;
            m_pPool->ReturnOne(pNode);
        }

        PoolType *m_pPool;
        QLNode *m_pHead;
        QLNode *m_pTail;
        unsigned int m_Count;
    };
}

#endif // FUN_RUNTIME_QLIST_H
