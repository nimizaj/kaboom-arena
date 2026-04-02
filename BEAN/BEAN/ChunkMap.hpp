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

    // --- Floor-Is-Lava Runtime State ---
    float standTimer;
    float respawnTimer;
    int isCollapsed;
    int isTimedPlatform;
} Platform;

void ChunkMap_Load();
void ChunkMap_Init();
void ChunkMap_Update(float dt, float playerX);
void ChunkMap_Draw();
void ChunkMap_Unload();

const Platform* ChunkMap_GetPlatforms();
int ChunkMap_GetPlatformCount();
void ChunkMap_GetCollisionRectsNear(const AABB& area, std::vector<AABB>& outRects);

bool ChunkMap_GetRandomSpawnPlatformPosition(float* outX, float* outY);
bool ChunkMap_GetRandomHazardSpawnX(float* outX);
bool ChunkMap_GetPlayerSpawnPosition(float* outX, float* outY);

void ChunkMap_ForcePhase(bool usePhaseA);
bool ChunkMap_IsPhaseA();
bool ChunkMap_IsPhaseWarning();
bool ChunkMap_IsPhaseTransition();
float ChunkMap_GetPhaseTimer();
float ChunkMap_GetPhaseWarningTimeRemaining();
float ChunkMap_GetPhaseTransitionProgress();
