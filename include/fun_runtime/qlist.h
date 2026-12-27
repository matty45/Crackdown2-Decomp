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
        // RuffKing's Term, expanded (CD2 0x8270CB28).
        ~cQList()
        {
            if (m_pPool)
            {
                Clear();
                m_pPool->SetOwner(0);
            }
            if (m_pPool)
            {
                delete m_pPool;
                m_pPool = 0;
            }
            m_pTail = 0;
            m_pHead = 0;
            m_Count = 0;
            m_pPool = 0;
        }
        virtual void PoolBeingDestroyed();
        QLNode *GetHead() { return m_pHead; }
        // RuffKing's RemoveAll (CD2 0x821E8A78).
        void Clear()
        {
            QLNode *pNode = m_pHead;
            while (pNode)
            {
                QLNode *pNext = pNode->m_pNext;
                m_pPool->ReturnOne(pNode);
                pNode = pNext;
            }
            m_Count = 0;
            m_pTail = 0;
            m_pHead = 0;
        }
        // RuffKing's name (inline there; its debug build asserts the list is empty first).
        void Init(PoolType *pPool)
        {
            m_pPool = pPool;
            pPool->SetOwner(this);
        }
        // CD2 0x82206E50; RuffKing's LinkNodeHead is expanded in it.
        T *AddHead()
        {
            QLNode *pNode = m_pPool->GetOne();
            if (!pNode)
                return 0;
            LinkNodeHead(pNode);
            return &pNode->m_Data;
        }
        void LinkNodeHead(QLNode *pNode)
        {
            if (m_pHead)
            {
                pNode->m_pPrev = 0;
                pNode->m_pNext = m_pHead;
                m_pHead->m_pPrev = pNode;
                m_pHead = pNode;
            }
            else
            {
                m_pHead = pNode;
                m_pHead->m_pPrev = 0;
                m_pHead->m_pNext = 0;
                m_pTail = m_pHead;
            }
            ++m_Count;
        }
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
