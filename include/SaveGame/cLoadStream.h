// STAND-IN: interface from RuffKing's SaveGame/cLoadStream.h. CD2 zone Load
// callbacks inline ReadBool as a one-byte Read call to 0x82767390.
// Member names and complete layout follow the same reference header; CD2 Read
// confirms the loaded flag, buffer and chunk-bound/cursor offsets below.
#ifndef SAVEGAME_CLOADSTREAM_H
#define SAVEGAME_CLOADSTREAM_H

#include "fun_runtime/heap.h"
#include "fun_runtime/stringc.h"
#include "SaveGame/save_types.h"
#include "cd2/layout.h"

namespace SaveGame
{
    class cLoadStream
    {
    public:
        cLoadStream(const void *pData, unsigned int nSize, unsigned int nVersion, unsigned int nVersionMinCompatible,
            eSaveType nType);
        // RuffKing has it out of line; CD2 expands it in its deleting destructor (0x82767C38).
        ~cLoadStream()
        {
            if (m_pBuffer)
            {
                Fun_Runtime::FunFree(m_pBuffer);
                m_pBuffer = 0;
            }
        }
        // CD2 0x822325E8; RuffKing's also returns the chunk's size through a pointer.
        eSaveChunk StartChunk();
        void EndChunk()
        {
            m_nCurrentSize = m_nNextChunk;
            m_CurrentChunk = eSaveChunk_Num;
        }
        void SkipChunk() { m_nCurrentSize = m_nNextChunk; }
        unsigned int RetVersion() const { return m_nCurrentVersion; }
        eSaveType SaveType() const { return m_nType; }
        bool ReadBool(bool &value) { return Read(&value, sizeof(value)); }
        // RuffKing's name; CD2 expands it in cGameModeManager::Load (0x82840B30).
        bool ReadInt32(int &value) { return Read(&value, sizeof(value)); }
        bool ReadUInt32(unsigned int &value) { return Read(&value, sizeof(value)); }
        template <typename T> bool ReadEnum(T &Value, T Min, T Max) { return ReadSimple(Value, Min, Max); }
        int LoadInt32(int value)
        {
            ReadInt32(value);
            return value;
        }
        // CD2's LTCG-specialised copies of ReadSimple<unsigned char> with constant ranges (descriptive names ours):
        // 0x827674A8 accepts 0..3 (a global mission state), 0x82767430 accepts 1..5 (a local mission/node state).
        bool ReadUInt8InRange0To3(unsigned char &value);
        bool ReadUInt8InRange1To5(unsigned char &value);
        bool Read(void *data, unsigned int size);

    private:
        unsigned int m_nVersion;
        unsigned int m_nVersionMinCompatible;
        bool m_bLoaded;
        unsigned int m_nBufferSize;
        unsigned char *m_pBuffer;
        eSaveChunk m_CurrentChunk;
        unsigned int m_nNextChunk;
        unsigned int m_nCurrentSize;
        unsigned int m_nCurrentVersion;
        eSaveType m_nType;
        Fun_Runtime::cStringc m_sTempNarrowString;

        // RuffKing's templates, out of line there; CD2 expands them in StartChunk (0x822325E8).
        template <typename T> bool ReadSimple(T &Value) { return Read(&Value, sizeof(T)); }
        template <typename T> bool ReadSimple(T &Value, const T &Min, const T &Max)
        {
            // Two returns, not one condition: the caller's unused read of an unread Value is counted once for each,
            // which decides its stack slot (StartChunk).
            T TempValue;
            if (!ReadSimple(TempValue))
                return false;
            if (TempValue >= Min && TempValue <= Max)
            {
                Value = TempValue;
                return true;
            }
            return false;
        }

        CD2_LAYOUT_CHECKS(cLoadStream,
            CD2_SIZE(cLoadStream, 0x44)
            CD2_OFFSET(cLoadStream, m_bLoaded, 0x8)
            CD2_OFFSET(cLoadStream, m_nBufferSize, 0xC)
            CD2_OFFSET(cLoadStream, m_pBuffer, 0x10)
            CD2_OFFSET(cLoadStream, m_nNextChunk, 0x18)
            CD2_OFFSET(cLoadStream, m_nCurrentSize, 0x1C))
    };
}

#endif
