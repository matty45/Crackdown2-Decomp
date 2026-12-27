// STAND-IN: member names and layout from RuffKing's SaveGame/cSaveStream.h.
// CD2 cVOAZone::Save (0x8280EE30) inlines the one-byte writer: validity at
// +0x3C, chunk size at +0x34 and Write_Direct at 0x8231E3C8.
#ifndef SAVEGAME_CSAVESTREAM_H
#define SAVEGAME_CSAVESTREAM_H

#include "fun_runtime/string.h"
#include "SaveGame/save_types.h"
#include "cd2/layout.h"

namespace SaveGame
{
    class cSaveStream
    {
    public:
        // CD2 expands it in Save (0x827678A0).
        cSaveStream(unsigned int nVersion, eSaveType nType) : m_nType(nType)
        {
            m_nVersion = nVersion;
            m_pBuffer = 0;
            m_nBufferSize = 0;
            m_nTotalSize = 0;
            m_CurrentChunk = eSaveChunk_Num;
            m_bFile = false;
            m_bValid = true;
        }
        ~cSaveStream();
        // RuffKing's also takes a version, 0 for the stream's own; CD2 passes none.
        void StartChunk(eSaveChunk ID);
        void EndChunk();
        const void *Data() const { return m_pBuffer; }
        unsigned int DataSize() const
        {
            unsigned int nSize = 0;
            if (m_pBuffer)
                nSize = m_nTotalSize;
            return nSize;
        }
        eSaveType SaveType() const { return m_nType; }
        void Write(const void *data, unsigned int size);
        void WriteUInt16(unsigned short value);
        void WriteUInt8(unsigned char value)
        {
            if (m_bValid)
            {
                Write_Direct(&value, sizeof(value));
                m_nChunkSize += sizeof(value);
            }
        }
        void WriteBool(bool value)
        {
            if (m_bValid)
            {
                Write_Direct(&value, sizeof(value));
                m_nChunkSize += sizeof(value);
            }
        }
        // RuffKing's template (its instances WriteSimple<bool>, <float>, <unsigned short> and <unsigned __int64> are
        // out of line there). CD2 expands it: cAgencyGarage's SavePrototypes (0x8247ABC0) writes its unsigned short
        // count from the stack and each 16-byte GUID with this validity test and chunk-size update.
        template <typename T> void WriteSimple(const T &Value)
        {
            if (m_bValid)
            {
                Write_Direct(&Value, sizeof(T));
                m_nChunkSize += sizeof(T);
            }
        }
        // CD2's mission Save bodies write a four-byte value with this exact validity test and chunk-size update
        // (cBeaconMission::Save 0x82465088 calls Write_Direct at 0x8231E3C8 five times).
        void WriteUInt32(const void *value)
        {
            if (m_bValid)
            {
                Write_Direct(value, 4);
                m_nChunkSize += 4;
            }
        }
        // RuffKing's by-value writers (cTODNotification::Save 0x82775730 inlines each: the argument is copied to a
        // stack slot before Write_Direct).
        void WriteReal(float value)
        {
            if (m_bValid)
            {
                Write_Direct(&value, sizeof(value));
                m_nChunkSize += sizeof(value);
            }
        }
        void WriteUInt32(unsigned int value)
        {
            if (m_bValid)
            {
                Write_Direct(&value, sizeof(value));
                m_nChunkSize += sizeof(value);
            }
        }
        void WriteInt8(char value)
        {
            if (m_bValid)
            {
                Write_Direct(&value, sizeof(value));
                m_nChunkSize += sizeof(value);
            }
        }

    private:
        unsigned int m_nVersion;
        Fun_Runtime::cString m_sFilename;
        bool m_bFile;
        unsigned char *m_pBuffer;
        unsigned int m_nBufferSize;
        unsigned int m_nTotalSize;
        eSaveChunk m_CurrentChunk;
        unsigned int m_nChunkSize;
        eSaveType m_nType;
        bool m_bValid;

        void WriteUInt32_Direct(unsigned int nValue) { Write_Direct(&nValue, sizeof(nValue)); }
        void Write_Direct(const void *data, unsigned int size);

        CD2_LAYOUT_CHECKS(cSaveStream,
            CD2_SIZE(cSaveStream, 0x40)
            CD2_OFFSET(cSaveStream, m_sFilename, 0x4)
            CD2_OFFSET(cSaveStream, m_nChunkSize, 0x34)
            CD2_OFFSET(cSaveStream, m_bValid, 0x3C))
    };
}

#endif
