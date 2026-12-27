// Xenon/Content.h: the save files on a storage device. STAND-IN: names from RuffKing's Content.h; only the parts that
// CD2's code reads are modelled, at the offsets it reads them from.
#ifndef XENON_CONTENT_H
#define XENON_CONTENT_H

#include "SaveGame/save_types.h"
#include "cd2/layout.h"
#include "cd2/memory.h"

namespace Content
{
    class File
    {
    public:
        unsigned char *RetCache() { return m_pCache; }
        unsigned long RetCacheSize() { return m_nCacheSize; }
        void Clean()
        {
            if (m_pCache)
            {
                delete[] m_pCache;
                m_pCache = 0;
                m_nCacheSize = 0;
            }
        }

    private:
        bool m_bIsOpen;                 // 0x0
        bool m_bIsCorrupt;              // 0x1
        unsigned long m_nLicenceMask;   // 0x4
        unsigned char *m_pCache;        // 0x8
        unsigned long m_nCacheSize;     // 0xC

        CD2_LAYOUT_CHECKS(File,
            CD2_OFFSET(File, m_pCache, 0x8)
            CD2_OFFSET(File, m_nCacheSize, 0xC))
    };

    struct ContentSaveData
    {
        virtual ~ContentSaveData();
        virtual void Register();
        virtual void Unregister();

        File *m_pFile;                  // 0x4
        bool m_bPreviewDataReady;       // 0x8
        bool m_bSavePending;            // 0x9
        bool m_bSaveInProcess;          // 0xA

        CD2_LAYOUT_CHECKS(ContentSaveData,
            CD2_OFFSET(ContentSaveData, m_pFile, 0x4)
            CD2_OFFSET(ContentSaveData, m_bSavePending, 0x9))
    };

    // CD2 0x837FA51C: the save chosen for each type, -1 for none; 0x837FA4F8: every save; 0x83090490: their versions.
    extern int g_nSelectedSaveID[SaveGame::eSaveType_Num];
    extern ContentSaveData *g_tTypeList[SaveGame::eSaveType_Num][3];
    extern int g_nVersionNumber[SaveGame::eSaveType_Num][3];

    inline bool IsSelected(SaveGame::eSaveType kSaveType) { return g_nSelectedSaveID[kSaveType] != -1; }
    inline int SelectedSaveID(SaveGame::eSaveType kSaveType) { return g_nSelectedSaveID[kSaveType]; }
    inline void SetVersionNumber(SaveGame::eSaveType kSaveType, int version)
    {
        g_nVersionNumber[kSaveType][g_nSelectedSaveID[kSaveType]] = version;
    }
    inline unsigned char *RetReadCache(SaveGame::eSaveType kSaveType)
    {
        return g_tTypeList[kSaveType][g_nSelectedSaveID[kSaveType]]->m_pFile->RetCache();
    }
    inline unsigned long RetReadCacheSize(SaveGame::eSaveType kSaveType)
    {
        return g_tTypeList[kSaveType][g_nSelectedSaveID[kSaveType]]->m_pFile->RetCacheSize();
    }
    inline void ClearReadCache(SaveGame::eSaveType kSaveType)
    {
        g_tTypeList[kSaveType][g_nSelectedSaveID[kSaveType]]->m_pFile->Clean();
    }

    bool HasReadCache(SaveGame::eSaveType kSaveType);                       // CD2 0x828FF278
    // CD2 0x828FEC50.
    void WriteSave(unsigned char nUserID, SaveGame::eSaveType kSaveType, const void *pData, int nDataSize);
}

#endif
