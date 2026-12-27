// SaveGame::Checksum: name, header and signature from Burn's and RuffKing's SaveGame/savegameutility.h, which have it
// inline. CD2 expands it in both users, cLoadStream::StartChunk (0x822325E8) and cSaveStream::EndChunk (0x822AFE78).
#ifndef SAVEGAME_SAVEGAMEUTILITY_H
#define SAVEGAME_SAVEGAMEUTILITY_H

namespace SaveGame
{
    // An exclusive or of the bytes, spelled with |, & and ~: CD2 has those three instructions, not an xor. The byte is
    // read into an unsigned int of its own: StartChunk's operand order needs it (indexing pData twice gives another).
    inline unsigned int Checksum(const unsigned char *pData, unsigned int nSize)
    {
        unsigned int nChecksum = 0;
        for (unsigned int i = 0; i < nSize; i++)
        {
            unsigned int nByte = pData[i];
            nChecksum = (nChecksum | nByte) & ~(nChecksum & nByte);
        }
        return nChecksum;
    }
}

#endif // SAVEGAME_SAVEGAMEUTILITY_H
