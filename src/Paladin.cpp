/**
@file Paladin.cpp
@brief brief for the file.

Longer for the file.
*/
// clang-format off
#include <windows.h> //for OutputDebugString
#include "Paladin.h"
#include <cassert>
#include <cstddef>
#include <debugapi.h>
#include <stdio.h>
// clang-format on

/**
this is an amazing documentation.
for this amazing function. Look at it, it's so simple and elegeant.

*/

#define Assert(Expression)                                                                         \
    if (!(Expression))                                                                             \
    {                                                                                              \
        *(int *)0 = 0;                                                                             \
    }

int32 StrLen(const char *s)
{
    int32 result = 0;
    while (*s)
    {
        result++;
        s++;
    }
    return result;
}

inline internal int32 RoundReal32ToInt32(real32 real32)
{
    int32 result = (int32)roundf(real32);
    return result;
}

inline internal uint32 RoundReal32ToUint32(real32 real32)
{
    // int32 result = (int32)lrintf(Real32); //this uses intrinsic
    uint32 Result = (uint32)roundf(real32);
    return Result;
}

// NOTE: Move math out to its own file.
internal inline int32 FloorReal32ToInt32(real32 real32)
{
    int32 result = (int32)floorf(real32);
    return result;
}

inline int32 truncateReal32ToInt32(real32 real)
{
    // NOTE: Always truncates towards 0, might want to use floor instead.
    int32 result = (int32)real;
    return result;
}

internal void ColorWholeBuffer(offscreen_buffer *buffer, int32 red, int32 green, int32 blue)
{
    int32 pixelCount = buffer->width * buffer->height;
    uint8 *pixelByte = (uint8 *)buffer->memory;
    for (int i = 0; i < pixelCount; i++)
    {
        *pixelByte++ = blue;
        *pixelByte++ = green;
        *pixelByte++ = red;
        pixelByte++;
    }
}

internal void DrawRectangle(offscreen_buffer *buffer,
                            real32 realMinX,
                            real32 realMinY,
                            real32 realMaxX,
                            real32 realMaxY,
                            real32 R,
                            real32 G,
                            real32 B)
{
    int32 minX = RoundReal32ToInt32(realMinX);
    int32 minY = RoundReal32ToInt32(realMinY);
    int32 maxX = RoundReal32ToInt32(realMaxX);
    int32 maxY = RoundReal32ToInt32(realMaxY);

    if (minX < 0)
        minX = 0;

    if (minY < 0)
        minY = 0;

    if (maxX > buffer->width)
        maxX = buffer->width;

    if (maxY > buffer->height)
        maxY = buffer->height;

    uint32 color = (RoundReal32ToInt32(B * 255.0f) + (RoundReal32ToInt32(G * 255.0f) << 8) +
                    (RoundReal32ToInt32(R * 255.0f) << 16));

    uint8 *row = ((uint8 *)buffer->memory) + minX * buffer->bytesPerPixel + minY * buffer->stride;
    for (int y = minY; y < maxY; y++)
    {
        uint32 *pixel = (uint32 *)row;
        for (int x = minX; x < maxX; x++)
        {
            *pixel++ = color;
        }
        row += buffer->stride;
    }
}

internal void RenderWeirdGradient(offscreen_buffer *buffer, int64 count, bool32 enable)
{
    int32 localCount = 0;
    for (int row = 0; row < buffer->height; row++)
    {
        for (int pxCount = 0; pxCount < buffer->width; pxCount++)
        {
            int32 *pixel = (int32 *)buffer->memory;
            pixel += row * buffer->width + pxCount;
            uint8 *pixelByte = (uint8 *)pixel;
            *pixelByte++ = ((row + count) * enable) % 256;
            *pixelByte++ = ((pxCount + count) * enable) % 256;
            *pixelByte++ = (row + pxCount - count) * enable % 256;
        }
    }
}

internal inline tile_chunk_position GetChunkPositionFor(tile_map *tileMap,
                                                        uint32 absTileX,
                                                        uint32 absTileY)
{
    tile_chunk_position result;

    result.chunkX = absTileX >> tileMap->chunkShift;
    result.chunkY = absTileY >> tileMap->chunkShift;
    result.tileX = absTileX & tileMap->chunkMask;
    result.tileY = absTileY & tileMap->chunkMask;

    return result;
}

internal uint32 _UnpackGetChunk(uint32 coord)
{
    uint32 result = coord >> 8;
    return result;
}

internal uint32 _UnpackGetTile(uint32 coord)
{
    uint32 result = coord & ((1 << 8) - 1);
    return result;
}

internal uint32 PackChunkAndTile(uint32 chunk, uint32 tile)
{
    uint32 result = (chunk << 8) + tile;
    return result;
}

internal void InitializeArena(memory_arena *arena, size_t size, uint8 *base)
{
    arena->size = size;
    arena->base = base;
    arena->used = 0;
}

#define PushSize(arena, type) (type *)PushSize_(arena, sizeof(type))
#define PushArray(arena, count, type) (type *)PushSize_(arena, count * sizeof(type))
void *PushSize_(memory_arena *arena, size_t size)
{
    uint8 *result = arena->base + arena->used;
    arena->used += size;
    return result;
}

internal inline chunk *GetChunk(tile_map *tileMap, uint32 chunkX, uint32 chunkY)
{
    chunk *result = tileMap->chunks + chunkY * tileMap->chunkCountX + chunkX;
    return result;
}
internal inline tile *GetTileFromChunk(chunk *chunk, uint32 tilesPerChunkSide, uint32 tileX, uint32 tileY){
    tile *result =  chunk->tiles + tileY * tilesPerChunkSide +tileX;
    return result;
}

internal void SetTile(
    memory_arena *arena, tile_map *tileMap, uint32 absTileX, uint32 absTileY, tile tileToSet)
{
    tile_chunk_position playerTileChunk = GetChunkPositionFor(tileMap, absTileX, absTileY);
    assert(playerTileChunk.chunkX < tileMap->chunkCountX);
    assert(playerTileChunk.chunkY < tileMap->chunkCountY);

    chunk *targetChunk = GetChunk(tileMap, playerTileChunk.chunkX, playerTileChunk.chunkY);
    if (targetChunk->tiles == 0)
    {
        targetChunk->tiles = PushArray(arena, tileMap->chunkDim * tileMap->chunkDim, tile);
    }

    tile *targetTile = GetTileFromChunk(targetChunk , tileMap->chunkDim , playerTileChunk.tileX, playerTileChunk.tileY);
    targetTile->field = tileToSet.field;
}

/**
 * !!!Returns 0 if tile does not exist
 */
internal tile *GetTile(uint32 absTileX, uint32 absTileY, tile_map *tileMap, memory_arena *arena)
{
    tile_chunk_position tileChunk = GetChunkPositionFor(tileMap, absTileX, absTileY);
    if (tileChunk.chunkX < tileMap->chunkCountX && tileChunk.chunkY < tileMap->chunkCountY)
    {
        chunk *targetChunk =
            tileMap->chunks + tileChunk.chunkY * tileMap->chunkCountX + tileChunk.chunkX;

        if (targetChunk->tiles)
        {
            tile *targetTile =
                targetChunk->tiles + tileChunk.tileY * tileMap->chunkDim + tileChunk.tileX;
            return targetTile;
        }
        else
        {
            return 0;
        }
    }
    else
    {
        return 0;
    }

    // assert(tileChunk.chunkX < tileMap->chunkCountX);
    // assert(tileChunk.chunkY < tileMap->chunkCountY);
}

internal bool32 PointIsEmpty(world_position point, tile_map *tileMap, memory_arena *arena)
{
    bool32 result = 1;
    tile *tile = GetTile(point.absTileX, point.absTileY, tileMap, arena);
    if (tile->field == 1)
    {
        result = 0;
    }
    return result;
}

internal inline void ReCanonicalizeCoord(uint32 *absCoord,
                                         real32 *tileRelativeCoord,
                                         tile_map *tileMap)
{
    int32 wholeTilesTraveled = FloorReal32ToInt32(*tileRelativeCoord / tileMap->tileDimInM);

    *absCoord += wholeTilesTraveled;
    *tileRelativeCoord -= wholeTilesTraveled * tileMap->tileDimInM;

    Assert(*tileRelativeCoord >= 0);
    Assert(*tileRelativeCoord <= tileMap->tileDimInPx);
}

inline world_position ReCanonicalizePos(world_position pos, tile_map *tileMap)
{
    world_position result = pos;

    ReCanonicalizeCoord(&result.absTileX, &result.relTileX, tileMap);
    ReCanonicalizeCoord(&result.absTileY, &result.relTileY, tileMap);

    return result;
}

internal void UpdateAndRender(offscreen_buffer *buffer,
                              game_input *input,
                              int64 frameCount,
                              game_memory *gameMemory)
{

    assert(gameMemory->permanentStorageSize >= sizeof(game_state));
    game_state *state = (game_state *)gameMemory->permanentStorage;
    tile_map *tileMap = &state->tileMap;

    if (!gameMemory->isInitialized)
    {
        state->playerPos.absTileX = 2; // chunk 0, tile 0
        state->playerPos.absTileY = 2; // chunk 0, tile 0
        state->playerPos.relTileX = 0.5f;
        state->playerPos.relTileY = 0.5f;
        state->playerSpeedMpS = 2.0f;

        InitializeArena(&state->arena,
                        gameMemory->permanentStorageSize - sizeof(game_state),
                        (uint8 *)((game_state *)gameMemory->permanentStorage + 1));

        tileMap->chunkCountX = 100;
        tileMap->chunkCountY = 100;

        tileMap->chunkShift = 2;
        tileMap->chunkMask = (1 << tileMap->chunkShift) - 1;
        // NOTE: So the chunks are 2^chunkShift by 2^chunkShift tiles
        tileMap->chunkDim = 256;

        tileMap->tileDimInPx = 19;
        tileMap->tileDimInM = 1.0f;
        tileMap->pxPerMeter = (real32)((real32)tileMap->tileDimInPx / tileMap->tileDimInM);

        tileMap->chunks =
            PushArray(&state->arena, tileMap->chunkCountX * tileMap->chunkCountY, chunk);

        tile tileChunk[9][17] = {{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
                                 {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
                                 {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};
        tile fullTile = {};
        fullTile.field = 1;
        world_position fakePos = {};

        for (int tileY = 0; tileY < 9; tileY++)
        {
            for (int tileX = 0; tileX < 17; tileX++)
            {
                uint32 chunkX = tileX / tileMap->tileDimInPx;
                uint32 chunkY = tileY / tileMap->tileDimInPx;
                uint32 canonTileX = tileX - chunkX * tileMap->tileDimInPx;
                uint32 canonTileY = tileY - chunkY * tileMap->tileDimInPx;

                fullTile.field = tileChunk[tileY][tileX].field;
                SetTile(&state->arena,
                        tileMap,
                        PackChunkAndTile(chunkX, canonTileX),
                        PackChunkAndTile(chunkY, canonTileY),
                        fullTile);
            }
        }

        gameMemory->isInitialized = true;
    }

    real32 playerWidthM = tileMap->tileDimInM * 0.66f;
    real32 playerHeightM = tileMap->tileDimInM;

    world_position tempPlayerPos = state->playerPos;

    real32 playerToMoveM = input->dTForFrame * state->playerSpeedMpS;
    if (input->up.endedDown)
    {
        tempPlayerPos.relTileY += playerToMoveM;
    }
    if (input->down.endedDown)
    {
        tempPlayerPos.relTileY -= playerToMoveM;
    }
    if (input->left.endedDown)
    {
        tempPlayerPos.relTileX -= playerToMoveM;
    }
    if (input->right.endedDown)
    {
        tempPlayerPos.relTileX += playerToMoveM;
    }
    tempPlayerPos = ReCanonicalizePos(tempPlayerPos, tileMap);

    world_position playerBottom = tempPlayerPos;
    playerBottom.relTileY -= playerHeightM / 2.0f;
    playerBottom = ReCanonicalizePos(playerBottom, tileMap);

    world_position playerBottomLeft = playerBottom;
    playerBottomLeft.relTileX -= playerWidthM / 2.0f;
    playerBottomLeft = ReCanonicalizePos(playerBottomLeft, tileMap);

    world_position playerBottomRight = playerBottom;
    playerBottomRight.relTileX += playerWidthM / 2.0f;
    playerBottomRight = ReCanonicalizePos(playerBottomRight, tileMap);

    if (PointIsEmpty(playerBottom, tileMap, &state->arena) &&
        PointIsEmpty(playerBottomLeft, tileMap, &state->arena) &&
        PointIsEmpty(playerBottomRight, tileMap, &state->arena))
    {
        state->playerPos = tempPlayerPos;
    }

#if 0
    if (frameCount % 60 == 0)
    {
        char textBuffer[255];
        sprintf_s(textBuffer,
                  sizeof(textBuffer),
                  "tileRelX: %f\ntileRelY: %f\ntileX: %d\ntileY: %d\nchunkX: %d\nchunkY: %d\n",
                  state->playerPos.tileRelX,
                  state->playerPos.tileRelY,
                  UnpackGetTile(state->playerPos.tileX),
                  UnpackGetTile(state->playerPos.tileY),
                  UnpackGetChunk(state->playerPos.tileX),
                  UnpackGetChunk(state->playerPos.tileY));
        OutputDebugString(textBuffer);
    }
#endif

    RenderWeirdGradient(buffer, frameCount, (true));

    world_position *playerPos = &state->playerPos;
    world_position cameraPos = *playerPos;

    int32 tileCountPerScreenWidth = (buffer->width / tileMap->pxPerMeter) / tileMap->tileDimInM + 1;
    int32 tileCountPerScreenHeight =
        (buffer->height / tileMap->pxPerMeter) / tileMap->tileDimInM + 1;

    world_position bottomLeftTile = cameraPos;
    bottomLeftTile.absTileX -= tileCountPerScreenWidth / 2;
    bottomLeftTile.absTileY -= tileCountPerScreenHeight / 2;

    for (int32 column = 0; column < tileCountPerScreenWidth; column++)
    {
        for (int32 row = 0; row < tileCountPerScreenHeight; row++)
        {
            uint32 absTileX = bottomLeftTile.absTileX + column;
            uint32 absTileY = bottomLeftTile.absTileY + row;
            tile *tile = GetTile(absTileX, absTileY, tileMap, &state->arena);

            if (tile)
            {
                int32 tileValue = tile->field;
                real32 shadeOfGrey = 0.5f;
                if (tileValue == 1)
                {
                    shadeOfGrey = 1.0f;
                }

                if (absTileX == playerPos->absTileX && absTileY == playerPos->absTileY)
                {
                    shadeOfGrey = 0.0f;
                }

                real32 minX =
                    column * tileMap->tileDimInPx - cameraPos.relTileX * tileMap->pxPerMeter;
                real32 minY = buffer->height - (row * tileMap->tileDimInPx -
                                                cameraPos.relTileY * tileMap->pxPerMeter);
                real32 maxX = minX + tileMap->tileDimInPx;
                real32 maxY = minY - tileMap->tileDimInPx;

                DrawRectangle(buffer,
                              minX,
                              maxY,
                              maxX,
                              minY,
                              shadeOfGrey,
                              shadeOfGrey,
                              shadeOfGrey);
            }
        }
    }

    // Will attempt to draw player rn

    real32 playerMinX = (buffer->width / 2.0f) +
                        (((cameraPos.absTileX - playerPos->absTileX) * tileMap->tileDimInM +
                          cameraPos.relTileX - playerPos->relTileX) -
                         playerWidthM / 2.0f) *
                            tileMap->pxPerMeter;
    real32 playerMinY =
        buffer->height - ((buffer->height / 2.0f) +
                          (((cameraPos.absTileY - playerPos->absTileY) * tileMap->tileDimInM +
                            cameraPos.relTileY - playerPos->relTileY) -
                           playerHeightM / 2.0f) *
                              tileMap->pxPerMeter);

    // real32 playerMinX = (buffer->width / 2.0f) - (playerWidthM / 2.0f) * tileMap->pxPerMeter;
    // real32 playerMinY = buffer->height / 2.0f + (playerHeightM / 2.0f) * tileMap->pxPerMeter;
    real32 playerMaxX = playerMinX + playerWidthM * tileMap->pxPerMeter;
    real32 playerMaxY = playerMinY - playerHeightM * tileMap->pxPerMeter;

    DrawRectangle(buffer, playerMinX, playerMaxY, playerMaxX, playerMinY, 0, 1, 1);
    // tile_chunk_position playerTileChunk =
    //     GetChunkPositionFor(tileMap, state->playerPos.absTileX, state->playerPos.absTileY);

    // int32 pxPerChunk = (int32)((real32)tileMap->chunkDim * (real32)tileMap->tileDimInM *
    //                            (real32)tileMap->pxPerMeter);
    // int32 pxPerTile = (int32)((real32)tileMap->tileDimInM * (real32)tileMap->pxPerMeter);

    // int32 playerPixelX = playerTileChunk.chunkX * pxPerChunk + playerTileChunk.tileX * pxPerTile
    // +
    //                      playerPos->relTileX * tileMap->pxPerMeter;

    // int32 playerPixelY = playerTileChunk.chunkY * pxPerChunk + playerTileChunk.tileY * pxPerTile
    // +
    //                      playerPos->relTileY * tileMap->pxPerMeter;

    // int32 cameraX = playerPixelX - buffer->width / 2;
    // int32 cameraY = playerPixelY - buffer->height / 2;

    // // {
    // //     int32 offsetX = -cameraX;
    // //     int32 offsetY = -cameraY;

    // //     for (int y = 0; y < tileMap->chunkCountX; y++)
    // //     {
    // //         offsetX = -cameraX;
    // //         for (int x = 0; x < tileMap->chunkCountY; x++)
    // //         {
    // //             RenderChunk(buffer, state, tileMap->tileDimInPx, x, y, offsetX, offsetY);
    // //             offsetX += tileMap->tileDimInPx * tileMap->chunkDim;
    // //         }
    // //         offsetY += tileMap->tileDimInPx * tileMap->chunkDim;
    // //     }
    // // }

    // int32 offsetX = -cameraX;
    // int32 offsetY = -cameraY;

    // DrawRectangle(
    //     buffer,
    //     (real32)offsetX +
    //         ((((real32)(playerTileChunk.tileX + playerTileChunk.chunkX * tileMap->chunkDim)) *
    //               tileMap->tileDimInM +
    //           state->playerPos.relTileX) *
    //              tileMap->tileDimInPx -
    //          playerWidth / 2.0f * tileMap->pxPerMeter),
    //     (real32)offsetY +
    //         ((((real32)(playerTileChunk.tileY + playerTileChunk.chunkY * tileMap->chunkDim)) *
    //               tileMap->tileDimInM +
    //           state->playerPos.relTileY) *
    //              tileMap->tileDimInPx -
    //          playerHeight * tileMap->pxPerMeter),
    //     (real32)offsetX +
    //         ((((real32)(playerTileChunk.tileX + playerTileChunk.chunkX * tileMap->chunkDim)) *
    //               tileMap->tileDimInM +
    //           state->playerPos.relTileX) *
    //              tileMap->tileDimInPx +
    //          playerWidth / 2.0f * tileMap->pxPerMeter),
    //     (real32)offsetY +
    //         ((((real32)(playerTileChunk.tileY + playerTileChunk.chunkY * tileMap->chunkDim)) *
    //               tileMap->tileDimInM +
    //           state->playerPos.relTileY) *
    //          tileMap->tileDimInPx),
    //     0,
    //     1,
    //     1);
}
