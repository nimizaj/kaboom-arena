// ============================================================
// path: BEAN/BEAN/ChunkMap.hpp
// ============================================================
#pragma once
#include "AEEngine.h"
#include "Collision.hpp"
#include <vector>

typedef struct Platform
{
    AEVec2 position;
    AEVec2 scale;
    float rotation;
    int Current_State;
    AEGfxTexture* pTex;
    u32 color;
} Platform;

#define GET_PLATFORM_INSTANCE_NUM 20

enum ChunkTileType
{
    CHUNK_TILE_EMPTY = 0,
    CHUNK_TILE_SOLID = 1
};

void ChunkMap_Load();
void ChunkMap_Init();
void ChunkMap_Update(float dt, float playerX);
void ChunkMap_Draw();
void ChunkMap_Unload();

const Platform* ChunkMap_GetPlatforms();
int ChunkMap_GetPlatformCount();
void ChunkMap_GetCollisionRectsNear(const AABB& area, std::vector<AABB>& outRects);
bool ChunkMap_GetRandomSpawnPlatformPosition(float* outX, float* outY);

bool ChunkMap_IsPhaseA();
float ChunkMap_GetPhaseTimer();
