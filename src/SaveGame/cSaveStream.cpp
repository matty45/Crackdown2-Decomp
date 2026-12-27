// SaveGame::cSaveStream: interface and layout from RuffKing's source object;
// CD2's typed writers share Write_Direct with cVOAZone::Save.
#include <string.h>
#include "SaveGame/cSaveStream.h"
#include "SaveGame/savegameutility.h"
#include "fun_runtime/cFile.h"
#include "fun_runtime/heap.h"

namespace SaveGame
{
    // CD2 0x82767518.
    cSaveStream::~cSaveStream()
    {
        if (m_bFile && m_bValid)
        {
            Fun_Runtime::cFile File;
            if (Fun_Runtime::cFile::DoesFileExist(m_sFilename.c_str()))
            {
                if (!File.Open(m_sFilename.c_str(), GENERIC_WRITE, 0))
                    m_bValid = false;
            }
            else
            {
                if (!File.Create(m_sFilename.c_str(), GENERIC_WRITE))
                    m_bValid = false;
            }
            if (!File.Write(m_pBuffer, m_nTotalSize))
                m_bValid = false;
            File.Close();
        }
        if (m_pBuffer)
        {
            Fun_Runtime::FunFree(m_pBuffer);
            m_pBuffer = 0;
        }
    }

    // CD2 0x82767670.
    void cSaveStream::StartChunk(eSaveChunk ID)
    {
        if (m_bValid)
        {
            WriteUInt32_Direct('CRAK');
            WriteUInt32_Direct(m_nVersion);
            WriteUInt32_Direct(ID);
            // EndChunk fills in the checksum and the size.
            WriteUInt32_Direct(0);
            WriteUInt32_Direct(0);
            m_CurrentChunk = ID;
            m_nChunkSize = 0;
        }
    }

    void cSaveStream::Write(const void *data, unsigned int size)
    {
        if (m_bValid)
        {
            Write_Direct(data, size);
            m_nChunkSize += size;
        }
    }

    void cSaveStream::WriteUInt16(unsigned short value)
    {
        if (m_bValid)
        {
            Write_Direct(&value, sizeof(value));
            m_nChunkSize += sizeof(value);
        }
    }

    // CD2 0x822AFE78.
    void cSaveStream::EndChunk()
    {
        unsigned int nChecksum = Checksum(&m_pBuffer[m_nTotalSize - m_nChunkSize], m_nChunkSize);
        memcpy(&m_pBuffer[m_nTotalSize - m_nChunkSize - 8], &nChecksum, sizeof(nChecksum));
        memcpy(&m_pBuffer[m_nTotalSize - m_nChunkSize - 4], &m_nChunkSize, sizeof(m_nChunkSize));
        m_CurrentChunk = eSaveChunk_Num;
    }

    // CD2 0x8231E3C8.
    void cSaveStream::Write_Direct(const void *pData, unsigned int nDataSize)
    {
        if (m_nTotalSize + nDataSize > 0x19000)
        {
            m_bValid = false;
            return;
        }
        if (!m_pBuffer || m_nTotalSize + nDataSize > m_nBufferSize)
        {
            unsigned int nNewSize = m_nBufferSize * 2;
            if (m_nTotalSize + nDataSize > nNewSize)
                nNewSize = m_nTotalSize + nDataSize;
            unsigned char *pNewBuffer = static_cast<unsigned char *>(Fun_Runtime::FunMalloc(nNewSize, 16, 0));
            if (m_pBuffer)
            {
                memcpy(pNewBuffer, m_pBuffer, m_nBufferSize);
                if (m_pBuffer)
                {
                    Fun_Runtime::FunFree(m_pBuffer);
                    m_pBuffer = 0;
                }
            }
            m_pBuffer = pNewBuffer;
            m_nBufferSize = nNewSize;
        }
        memcpy(&m_pBuffer[m_nTotalSize], pData, nDataSize);
        m_nTotalSize += nDataSize;
    }
}
