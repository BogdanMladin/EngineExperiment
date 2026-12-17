/**
@file Paladin.h
@brief brief for the file.

Longer for the file.
*/

#include <cassert>
#include <cstddef>
#include <math.h>
#include <stdint.h>

#define internal static
#define local_persist static
#define global_variable static

#define Pi32 3.14159265359f

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef int32 bool32;

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef float real32;
typedef double real64;

#define Kilobytes(Value) ((Value) * 1024LL)
#define Megabytes(Value) (Kilobytes(Value) * 1024LL)
#define Gigabytes(Value) (Megabytes(Value) * 1024LL)
#define Terabytes(Value) (Gigabytes(Value) * 1024LL)

#define ArrayCount(array) (sizeof(array) / sizeof(array[1]))

typedef struct offscreen_buffer
{
    void *memory;
    int32 width;
    int32 height;
    int32 bytesPerPixel;
    int32 stride;
} offscreen_buffer;

typedef struct game_button_state
{
    int32 halfTransitionCount;
    bool32 endedDown;
} game_button_state;

typedef struct game_input
{
    union {
        game_button_state buttons[4];
        struct
        {
            game_button_state up;
            game_button_state down;
            game_button_state left;
            game_button_state right;
        };
    };

    real32 dTForFrame;
} game_input;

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

    bool32 isInitialized;

} game_memory;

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

typedef struct game_state
{
    world_position playerPos;
    real32 playerSpeedMpS;

    tile_map tileMap;
    memory_arena arena;
} game_state;

typedef struct read_file_result{
    void *bytes;
    uint64 fileSize;

} read_file_result;
