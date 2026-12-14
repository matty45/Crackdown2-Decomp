// Fun_Runtime::cHashTable: RuffKing's chashtable.h (names and layout from its PDB): a pool of list nodes, 1 << B
// bucket lists, the bucket count and its mask. The bodies are CD2's GUID map's (src/Editor/cGUIDLinker.cpp): a key's
// bucket is its hash masked, a bucket's nodes are searched from its head, and Remove keeps walking from the node it
// unlinked, whose next link it has just cleared.
#ifndef FUN_RUNTIME_HASHTABLE_H
#define FUN_RUNTIME_HASHTABLE_H

#include "fun_runtime/qlist.h"

namespace Fun_Runtime
{
    template <class K, class V, unsigned int B, unsigned int N, class H, class E>
    class cHashTable
    {
    public:
        struct HashNode
        {
            unsigned int nOrigHashedValue;
            unsigned int nReducedHashValue;
            K IndexValue;
            V DataValue;
        };
        typedef cQNode<HashNode> QLNode;

        cHashTable() : m_nNumLists(1 << B), m_nMask((1 << B) - 1)
        {
            for (unsigned int i = 0; i < m_nNumLists; ++i)
                m_aLists[i].Init(&m_Pool);
        }

        void Insert(const K &Position, const V &Data)
        {
            unsigned int nHash = H()(Position);
            unsigned int nBucket = nHash & m_nMask;
            for (QLNode *pNode = m_aLists[nBucket].GetHead(); pNode; pNode = pNode->m_pNext)
            {
                if (pNode->m_Data.nOrigHashedValue == nHash && E()(pNode->m_Data.IndexValue, Position))
                {
                    pNode->m_Data.DataValue = Data;
                    return;
                }
            }
            HashNode *pNew = m_aLists[nBucket].AddHead();
            if (pNew)
            {
                pNew->nOrigHashedValue = nHash;
                pNew->nReducedHashValue = nBucket;
                pNew->IndexValue = Position;
                pNew->DataValue = Data;
            }
        }

        V *find(const K &Position)
        {
            unsigned int nHash = H()(Position);
            for (QLNode *pNode = m_aLists[nHash & m_nMask].GetHead(); pNode; pNode = pNode->m_pNext)
            {
                if (pNode->m_Data.nOrigHashedValue == nHash && E()(pNode->m_Data.IndexValue, Position))
                    return &pNode->m_Data.DataValue;
            }
            return 0;
        }

        void Remove(const K &Position)
        {
            unsigned int nHash = H()(Position);
            unsigned int nBucket = nHash & m_nMask;
            for (QLNode *pNode = m_aLists[nBucket].GetHead(); pNode; pNode = pNode->m_pNext)
            {
                if (pNode->m_Data.nOrigHashedValue == nHash && E()(pNode->m_Data.IndexValue, Position))
                    m_aLists[nBucket].RemoveNode(pNode);
            }
        }

    private:
        cPool<QLNode, N> m_Pool;
        cQList<HashNode, 1, 0> m_aLists[1 << B];
        unsigned int m_nNumLists;
        unsigned int m_nMask;
    };
}

#endif // FUN_RUNTIME_HASHTABLE_H
