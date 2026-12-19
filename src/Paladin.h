#if !defined(PALADIN_H)
/**
@file
@brief brief for the file.

Longer for the file.
*/

#include "paladin_platform.h"

#include <cassert>
#include <cstddef>
#include <math.h>

typedef struct tile
{
    uint32 field;
} tile;

typedef struct tile_chunk_position
{
    uint32 chunkX;
    uint32 chunkY;

    uint32 tileX;
    uint32 tileY;
} tile_chunk_position;

typedef struct world_position
{
    uint32 absTileX;
    uint32 absTileY;

    real32 relTileX;
    real32 relTileY;

} world_position;

typedef struct chunk
{
    tile *tiles;
} chunk;

typedef struct tile_map
{
    uint32 chunkShift;
    uint32 chunkMask;
    uint32 chunkDim;

    real32 tileDimInM;

    int32 chunkCountX;
    int32 chunkCountY;

    chunk *chunks;
} tile_map;

typedef struct memory_arena
{
    uint8 *base;
    size_t size;
    size_t used;
} memory_arena;

typedef struct game_memory
{
    uint64 permanentStorageSize;
    void *permanentStorage;

    memory_arena arena;

    debug_win32_read_entire_file *DEBUGWin32ReadEntireFile;
    debug_win32_write_entire_file *DEBUGWin32WriteEntireFile;
    debug_win32_free_file_memory *DEBUGPlatformFreeFileMemory;

    bool32 isInitialized;
} game_memory;

typedef struct game_state
{
    world_position playerPos;
    real32 playerSpeedMpS;

    tile_map tileMap;
    memory_arena arena;
} game_state;

#define PALADIN_H
#endif
