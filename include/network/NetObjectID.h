// CNetHashTable (Crackdown 2): the tables that find a replicated object by its network ID, one per network data type.
// Names and layout from RuffKing (Network/NetObjectID.h); CD2's constructor (0x82820F70), Find (0x82821108) and Add
// (0x82821208) confirm the layout. CD2's array of tables is at 0x83801580.
#ifndef CD2_NETWORK_NETOBJECTID_H
#define CD2_NETWORK_NETOBJECTID_H

#include "cd2/layout.h"

class CNetHashTable
{
public:
    enum eMunges
    {
        Munge_Shift = 0,
        Munge_Eor_MaskShift,
        Munge_Eor_16,
        Munge_Add_16,
        Munge_Eor_8,
        Munge_Add_8,
    };

    // RuffKing's also takes the initial shift, data list size, munge selector and data item size, all with constant
    // arguments; CD2's keeps the mask and the size.
    CNetHashTable(unsigned int initialHashMask, unsigned int hashTableSize);
    void *Find(unsigned int hashData);
    bool Add(unsigned int hashData, void *pData);
    bool Empty();
    // RuffKing's name; CD2 0x821D9048.
    bool Delete(unsigned int hashData);

    static void NetObjectCreateHashTable(unsigned int size, unsigned int type);
    static bool NetObjectIDAdd(unsigned int objectID, unsigned int type, void *pData); // CD2 0x82821450
    // Out of line in RuffKing; CD2 expands it into its callers.
    static void *NetObjectIDFind(unsigned int objectID, unsigned int type)
    {
        if (gpNetObjectHashTables[type])
            return gpNetObjectHashTables[type]->Find(objectID);
        return 0;
    }

    // Out of line in RuffKing; CD2 expands it into its callers.
    static bool NetObjectIDDelete(unsigned int objectID, unsigned int type)
    {
        CNetHashTable *pTable = gpNetObjectHashTables[type];
        bool bDeleted = false;
        if (objectID != 0xFFFFFFFF)
            bDeleted = pTable->Delete(objectID);
        return bDeleted;
    }

    static CNetHashTable *gpNetObjectHashTables[16];

private:
    struct SHashDataList
    {
        unsigned int hash;                      // 0x0
        void *pData;                            // 0x4
    };
    struct SHashLinkedList
    {
        unsigned short flags;                   // 0x0
        unsigned short localListCount;          // 0x2
        SHashDataList *pHashDataList;           // 0x4
        SHashLinkedList *pNext;                 // 0x8
    };
    struct SHashArray
    {
        unsigned int totalListCount;            // 0x0
        SHashLinkedList *pHashLinkedList;       // 0x4
    };

    unsigned int m_totalHashTableCount;         // 0x0
    unsigned int m_maskShift;                   // 0x4
    unsigned int m_hashMask;                    // 0x8
    unsigned int m_hashShift;                   // 0xC
    unsigned int m_hashTableSize;               // 0x10
    unsigned int m_hashDataListSize;            // 0x14
    unsigned int m_mungeSelector;               // 0x18
    SHashArray *m_pHashArray;                   // 0x1C

    CD2_LAYOUT_CHECKS(CNetHashTable,
        CD2_SIZE(CNetHashTable, 0x20)
        CD2_OFFSET(CNetHashTable, m_mungeSelector, 0x18)
        CD2_OFFSET(CNetHashTable, m_pHashArray, 0x1C))
};

#endif // CD2_NETWORK_NETOBJECTID_H
