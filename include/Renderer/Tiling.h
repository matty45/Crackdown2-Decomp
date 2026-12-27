// The predicated tiling tables: statics of a header, so every object that includes it has its own copy (RuffKing's PDB lists
// them, with these names, in 29 objects; CD2 has 35 copies, for example 0x83096184 and 0x830963F0). The values are CD2's.
#ifndef RENDERER_TILING_H
#define RENDERER_TILING_H

#include <xtl.h>

extern unsigned int g_TilingMode;       // CD2 0x83801168; the index of the tables

static const unsigned int c_NumTiles[1] = { 2 };
static D3DRECT g_TilingRects[1][2] =
{
    { { 0, 0, 0x500, 0x1E4 }, { 0, 0x1E0, 0x500, 0x2D0 } }
};
static int g_TileVerticalOverlap[1] = { 4 };
static int g_TileNumFragments[1] = { 1 };

#endif
