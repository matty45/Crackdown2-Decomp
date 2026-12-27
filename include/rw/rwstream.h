// RenderWare 3.7's streams, as the game's RwLegacy port has them: CD2 0x82765B88 (open), 0x82765818 (read) and 0x82765A68
// (close). The names are RenderWare's (rwstream.h); the noise volumes open "d:\VFX\fog01.dat" with type 2 and access 1.
#ifndef RW_RWSTREAM_H
#define RW_RWSTREAM_H

struct RwStream;

enum RwStreamType
{
    rwNASTREAM = 0,
    rwSTREAMFILE,
    rwSTREAMFILENAME,
    rwSTREAMMEMORY,
    rwSTREAMCUSTOM
};

enum RwStreamAccessType
{
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD,
    rwSTREAMWRITE,
    rwSTREAMAPPEND
};

RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData);
unsigned int RwStreamRead(RwStream *stream, void *buffer, unsigned int length);
int RwStreamClose(RwStream *stream, void *pData);

#endif
