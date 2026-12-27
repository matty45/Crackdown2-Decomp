// STAND-IN handler-table prefix. RuffKing provides m_apChunkHandlers and enum names.
// CD2 UI construction/destruction stores the options handler at +0x40 of the manager
// loaded from 0x83800FF0: type 0, chunk 16. Assertions are absent in CD2's inline stores.
#ifndef SAVEGAME_CSAVEGAMEMANAGER_H
#define SAVEGAME_CSAVEGAMEMANAGER_H
#include "cd2/layout.h"
#include "SaveGame/save_types.h"
#include "SaveGame/cLoadSaveObject.h"
#include "SaveGame/cLoadStream.h"
#include "SaveGame/cSaveStream.h"
namespace SaveGame
{
    // RuffKing's enums live in save_types.h (shared with the stream headers).
    class cSaveGameManager
    {
        cLoadSaveObject *m_apChunkHandlers[3][24];
        // RuffKing: one flags byte tested against SF_AutoSavePermitted; CD2 tests bit 0 (CanAutoSave, 0x827677B0).
        unsigned char m_nFlags;                 // 0x120
        enum eSaveGameFlags { SF_AutoSavePermitted = 1 };
    public:
        bool IsAutoSavePermitted() { return (m_nFlags & SF_AutoSavePermitted) != 0; }
        // CD2 expands both in SaveGame.cpp's Save and Load (0x827678A0, 0x82767A58).
        void Save(cSaveStream *pStream)
        {
            eSaveType nType = pStream->SaveType();
            for (int i = eSaveChunk_EOF + 1; i < eSaveChunk_Num; i++)
            {
                cLoadSaveObject *pObject = m_apChunkHandlers[nType][i];
                if (pObject)
                {
                    pStream->StartChunk(static_cast<eSaveChunk>(i));
                    pObject->Save(pStream);
                    pStream->EndChunk();
                }
            }
            pStream->StartChunk(eSaveChunk_EOF);
            pStream->EndChunk();
        }
        bool Load(cLoadStream *pStream)
        {
            eSaveType nType = pStream->SaveType();
            eSaveChunk nChunk = pStream->StartChunk();
            while (nChunk != eSaveChunk_EOF)
            {
                if (nChunk >= eSaveChunk_Num)
                    return false;
                cLoadSaveObject *pObject = m_apChunkHandlers[nType][nChunk];
                if (pObject)
                {
                    pObject->Load(pStream);
                    pStream->EndChunk();
                }
                else
                    pStream->SkipChunk();
                nChunk = pStream->StartChunk();
            }
            return true;
        }
        void Register(eSaveType type, eSaveChunk chunk, cLoadSaveObject *object)
        {
            m_apChunkHandlers[type][chunk] = object;
        }
        void Unregister(eSaveType type, eSaveChunk chunk, cLoadSaveObject *)
        {
            m_apChunkHandlers[type][chunk] = 0;
        }
        CD2_LAYOUT_CHECKS(cSaveGameManager,
            CD2_OFFSET(cSaveGameManager, m_apChunkHandlers, 0)
            CD2_OFFSET(cSaveGameManager, m_nFlags, 0x120))
    };
}
namespace SaveGame
{
    // RuffKing's and Burn's accessor of the file static g_pSaveGameManager (CD2 0x83800FF0). CD2 expands it everywhere
    // and keeps no copy.
    cSaveGameManager *GetSaveGameManager();

    inline void Register(eSaveType type, eSaveChunk chunk, cLoadSaveObject *object)
    {
        GetSaveGameManager()->Register(type, chunk, object);
    }
    inline void Unregister(eSaveType type, eSaveChunk chunk, cLoadSaveObject *object)
    {
        GetSaveGameManager()->Unregister(type, chunk, object);
    }
}
#endif
