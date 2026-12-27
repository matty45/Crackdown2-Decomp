// SaveGame/cLoadStream.cpp: RuffKing's Libraries/Shared/SaveGame/cLoadStream.cpp.
#include <string.h>
#include "SaveGame/cLoadStream.h"
#include "SaveGame/savegameutility.h"
#include "fun_runtime/heap.h"

namespace SaveGame
{
    // CD2 0x827672B8.
    cLoadStream::cLoadStream(const void *pData, unsigned int nSize, unsigned int nVersion,
        unsigned int nVersionMinCompatible, eSaveType nType) :
        m_nCurrentVersion(-1), m_nType(nType)
    {
        m_nVersion = nVersion;
        m_nVersionMinCompatible = nVersionMinCompatible;
        m_pBuffer = 0;
        m_nCurrentSize = 0;
        m_CurrentChunk = eSaveChunk_Num;
        m_bLoaded = false;
        m_nBufferSize = nSize;
        m_pBuffer = static_cast<unsigned char *>(Fun_Runtime::FunMalloc(nSize, 16, 0));
        memcpy(m_pBuffer, pData, nSize);
        m_bLoaded = nSize != 0;
    }

    // CD2 0x82767390.
    bool cLoadStream::Read(void *pData, unsigned int nDataSize)
    {
        if (!m_bLoaded)
            return false;
        if (m_nCurrentSize + nDataSize > m_nNextChunk)
        {
            m_bLoaded = false;
            return false;
        }
        if (m_nCurrentSize + nDataSize > m_nBufferSize)
        {
            m_bLoaded = false;
            return false;
        }
        memcpy(pData, &m_pBuffer[m_nCurrentSize], nDataSize);
        m_nCurrentSize += nDataSize;
        return true;
    }

    // CD2 0x822325E8.
    eSaveChunk cLoadStream::StartChunk()
    {
        if (!m_bLoaded)
            return eSaveChunk_Num;

        m_nNextChunk = m_nBufferSize;

        unsigned int nMagic;
        if (!ReadUInt32(nMagic) || nMagic != 'CRAK')
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        if (!ReadUInt32(m_nCurrentVersion) || m_nCurrentVersion < m_nVersionMinCompatible
            || m_nCurrentVersion > m_nVersion)
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        eSaveChunk ID;
        if (!ReadEnum(ID, eSaveChunk_EOF, eSaveChunk_Num))
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        unsigned int nChecksum;
        if (!ReadUInt32(nChecksum))
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        unsigned int nSize;
        if (!ReadUInt32(nSize))
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        if (m_nCurrentSize + nSize > m_nBufferSize)
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        m_nNextChunk = m_nCurrentSize + nSize;
        if (Checksum(&m_pBuffer[m_nCurrentSize], nSize) != nChecksum)
        {
            m_bLoaded = false;
            return eSaveChunk_Num;
        }
        m_CurrentChunk = ID;
        return ID;
    }
}
